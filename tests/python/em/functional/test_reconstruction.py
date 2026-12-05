# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

IDENTITY = numpy.array(
	[[1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 1, 0]], dtype=numpy.float64
)

@pytest.mark.parametrize("n", [7, 8])
def test_insert_slices_places_a_projection_on_the_central_plane(
	n, __setup_context
):
	volume = numpy.random.default_rng(1).normal(size=(n, n, n))
	slices = numpy.fft.rfft2(volume.sum(axis=0))
	numerator, denominator = __setup_accumulators(n)

	numerator, denominator = rexlib.em.insert_slices(
		numerator,
		denominator,
		rexlib.from_dlpack(slices),
		rexlib.from_dlpack(IDENTITY.copy()),
		rexlib.from_dlpack(numpy.ones(n // 2 + 1)),
		rexlib.em.GriddingWindow.nearest(),
		context=__setup_context
	)

	weights = numpy.asarray(denominator)
	inserted = weights > 0
	assert numpy.all(weights[inserted] == 1)
	assert not numpy.any(inserted[1:])
	assert numpy.allclose(
		numpy.asarray(numerator)[inserted],
		numpy.fft.rfftn(volume)[inserted],
		atol=1e-9
	)

def test_insert_slices_accumulates_in_place(__setup_context):
	n = 8
	rng = numpy.random.default_rng(2)
	slices = numpy.fft.rfft2(rng.normal(size=(4, n, n)))
	transforms = numpy.repeat(IDENTITY[None], 4, axis=0)
	radial = numpy.ones(n // 2 + 1)
	window = rexlib.em.GriddingWindow.linear()

	whole = __setup_accumulators(n)
	rexlib.em.insert_slices(
		*whole,
		rexlib.from_dlpack(slices),
		rexlib.from_dlpack(transforms),
		rexlib.from_dlpack(radial),
		window,
		context=__setup_context,
		numerator_out=whole[0],
		denominator_out=whole[1]
	)

	split = __setup_accumulators(n)
	for part in (slice(0, 2), slice(2, 4)):
		rexlib.em.insert_slices(
			*split,
			rexlib.from_dlpack(numpy.ascontiguousarray(slices[part])),
			rexlib.from_dlpack(numpy.ascontiguousarray(transforms[part])),
			rexlib.from_dlpack(radial),
			window,
			context=__setup_context,
			numerator_out=split[0],
			denominator_out=split[1]
		)

	assert numpy.array_equal(numpy.asarray(split[0]), numpy.asarray(whole[0]))
	assert numpy.array_equal(numpy.asarray(split[1]), numpy.asarray(whole[1]))

def test_insert_weighted_slices_weights_the_denominator(__setup_context):
	n = 8
	slices = numpy.fft.rfft2(numpy.random.default_rng(3).normal(size=(n, n)))
	weights = numpy.full(slices.shape, 0.25)
	_, denominator = rexlib.em.insert_weighted_slices(
		*__setup_accumulators(n),
		rexlib.from_dlpack(slices),
		rexlib.from_dlpack(weights),
		rexlib.from_dlpack(IDENTITY.copy()),
		rexlib.from_dlpack(numpy.ones(n // 2 + 1)),
		rexlib.em.GriddingWindow.nearest(),
		context=__setup_context
	)

	inserted = numpy.asarray(denominator) > 0
	assert numpy.all(numpy.asarray(denominator)[inserted] == 0.25)

def test_insert_ctf_slices_weights_by_the_ctf(__setup_context):
	n = 8
	slices = numpy.ones((n, n // 2 + 1), dtype=numpy.complex128)
	ctf = numpy.array([15000, 15000, 0, 0], dtype=numpy.float64)
	numerator, denominator = rexlib.em.insert_ctf_slices(
		*__setup_accumulators(n),
		rexlib.from_dlpack(slices),
		rexlib.from_dlpack(IDENTITY.copy()),
		rexlib.from_dlpack(ctf),
		rexlib.from_dlpack(numpy.ones(n // 2 + 1)),
		rexlib.em.GriddingWindow.nearest(),
		rexlib.em.CtfOptics(300, 2.7, 0.1),
		1.5,
		context=__setup_context
	)

	# The zero frequency carries the amplitude contrast as its CTF.
	assert numpy.asarray(denominator)[0, 0, 0] == pytest.approx(0.01)
	assert numpy.asarray(numerator)[0, 0, 0] == pytest.approx(0.1)

@pytest.mark.parametrize("operation", ["plain", "weighted", "ctf"])
def test_insertions_default_to_no_shift_and_a_unit_weight(
	operation, __setup_context
):
	n = 8
	rng = numpy.random.default_rng(5)
	slices = numpy.fft.rfft2(rng.normal(size=(3, n, n)))
	transforms = numpy.repeat(IDENTITY[None], 3, axis=0)
	transforms[:, :2, 3] = rng.uniform(-1, 1, size=(3, 2))

	def insert(**hypotheses):
		return __insert(
			operation,
			rexlib.from_dlpack(slices),
			rexlib.from_dlpack(transforms),
			context=__setup_context,
			**hypotheses
		)

	default = insert()
	explicit = insert(
		shifts=rexlib.from_dlpack(numpy.zeros(2)),
		weights=rexlib.from_dlpack(numpy.ones(()))
	)

	assert numpy.any(numpy.asarray(default[1]) != 0)
	assert numpy.array_equal(
		numpy.asarray(default[0]), numpy.asarray(explicit[0])
	)
	assert numpy.array_equal(
		numpy.asarray(default[1]), numpy.asarray(explicit[1])
	)

@pytest.mark.parametrize("operation", ["plain", "weighted", "ctf"])
def test_insertions_take_a_shift_as_a_translation_and_scale_by_a_weight(
	operation, __setup_context
):
	n = 8
	rng = numpy.random.default_rng(6)
	slices = rexlib.from_dlpack(numpy.fft.rfft2(rng.normal(size=(n, n))))
	shift = numpy.array([1.25, -0.5])
	moved = IDENTITY.copy()
	moved[:2, 3] = shift

	result = __insert(
		operation,
		slices,
		rexlib.from_dlpack(IDENTITY.copy()),
		context=__setup_context,
		shifts=rexlib.from_dlpack(shift),
		weights=rexlib.from_dlpack(numpy.array(3.0))
	)
	expected = __insert(
		operation, slices, rexlib.from_dlpack(moved), context=__setup_context
	)

	assert numpy.allclose(
		numpy.asarray(result[0]), 3 * numpy.asarray(expected[0]), atol=1e-9
	)
	assert numpy.allclose(
		numpy.asarray(result[1]), 3 * numpy.asarray(expected[1]), atol=1e-12
	)

def test_insert_slices_inserts_a_table_of_weighted_hypotheses(
	__setup_context
):
	n = 8
	rng = numpy.random.default_rng(7)
	slices = numpy.fft.rfft2(rng.normal(size=(2, 1, 1, n, n)))
	transforms = numpy.repeat(IDENTITY[None, None], 3, axis=0)
	transforms[:, 0, :2, 3] = rng.uniform(-1, 1, size=(3, 2))
	shifts = rng.uniform(-2, 2, size=(4, 2))
	weights = rng.uniform(size=(2, 3, 4))
	radial = rexlib.from_dlpack(numpy.ones(n // 2 + 1))
	window = rexlib.em.GriddingWindow.linear()

	together = rexlib.em.insert_slices(
		*__setup_accumulators(n),
		rexlib.from_dlpack(slices),
		rexlib.from_dlpack(transforms),
		radial,
		window,
		rexlib.from_dlpack(shifts),
		rexlib.from_dlpack(weights),
		__setup_context
	)

	one_by_one = __setup_accumulators(n)
	for i, r, s in numpy.ndindex(2, 3, 4):
		rexlib.em.insert_slices(
			*one_by_one,
			rexlib.from_dlpack(numpy.ascontiguousarray(slices[i, 0, 0])),
			rexlib.from_dlpack(numpy.ascontiguousarray(transforms[r, 0])),
			radial,
			window,
			rexlib.from_dlpack(numpy.ascontiguousarray(shifts[s])),
			rexlib.from_dlpack(numpy.array(weights[i, r, s])),
			__setup_context,
			numerator_out=one_by_one[0],
			denominator_out=one_by_one[1]
		)

	assert numpy.allclose(
		numpy.asarray(together[0]), numpy.asarray(one_by_one[0]), atol=1e-9
	)
	assert numpy.allclose(
		numpy.asarray(together[1]), numpy.asarray(one_by_one[1]), atol=1e-12
	)

@pytest.mark.parametrize(
	"window",
	[
		rexlib.em.GriddingWindow.nearest(),
		rexlib.em.GriddingWindow.linear(),
		rexlib.em.GriddingWindow.kaiser_bessel(half_width=2.0, shape=9.0),
	],
	ids=["nearest", "linear", "kaiser_bessel"]
)
@pytest.mark.parametrize("dtype", [numpy.float32, numpy.float64])
def test_correct_gridding_3d_matches_a_reference(
	window, dtype, __setup_context
):
	volume = numpy.random.default_rng(9).uniform(
		1, 2, size=(2, 4, 5, 6)
	).astype(dtype)

	result = rexlib.em.correct_gridding_3d(
		rexlib.from_dlpack(volume), window, 16, __setup_context
	)

	values = numpy.asarray(result)
	assert values.dtype == dtype
	factors = [
		__window_transform(window, (numpy.arange(m) - m // 2) / 16)
		for m in volume.shape[1:]
	]
	expected = volume.astype(numpy.float64) / (
		factors[0][:, None, None] * factors[1][None, :, None]
		* factors[2][None, None, :]
	)
	tolerance = 1e-6 if dtype == numpy.float32 else 1e-12
	assert numpy.allclose(values, expected, rtol=tolerance, atol=0)

def test_correct_gridding_3d_corrects_a_view_and_writes_into_out(
	__setup_context
):
	padded = numpy.random.default_rng(11).uniform(1, 2, size=(12, 12, 12))
	memory = numpy.zeros((6, 6, 6))
	window = rexlib.em.GriddingWindow.linear()
	crop = rexlib.from_dlpack(padded[3:9, 3:9, 3:9])

	rexlib.em.correct_gridding_3d(
		crop, window, 12, __setup_context, out=rexlib.from_dlpack(memory)
	)

	factor = __window_transform(window, (numpy.arange(6) - 3) / 12)
	expected = padded[3:9, 3:9, 3:9] / (
		factor[:, None, None] * factor[None, :, None] * factor[None, None, :]
	)
	assert numpy.allclose(memory, expected, rtol=1e-12, atol=0)

def test_correct_gridding_3d_uses_the_active_context():
	with rexlib.device("cpu"):
		result = rexlib.em.correct_gridding_3d(
			rexlib.from_dlpack(numpy.ones((3, 3, 3))),
			rexlib.em.GriddingWindow.nearest(),
			grid_extent=8
		)

	assert numpy.asarray(result)[1, 1, 1] == 1

@pytest.mark.parametrize(
	("shape", "grid_extent"), [((4, 4), 8), ((4, 4, 4), 0)]
)
def test_correct_gridding_3d_rejects_what_the_operation_does(
	shape, grid_extent, __setup_context
):
	volume = rexlib.from_dlpack(numpy.ones(shape))
	window = rexlib.em.GriddingWindow.linear()

	with pytest.raises(ValueError):
		rexlib.em.correct_gridding_3d(
			volume, window, grid_extent, __setup_context
		)

def __window_transform(window, u):
	profile = window.profile
	if profile == rexlib.em.GriddingProfile.box:
		return numpy.sinc(u)
	if profile == rexlib.em.GriddingProfile.triangle:
		return numpy.sinc(u) ** 2
	beta = window.shape
	argument = beta**2 - (2 * numpy.pi * window.half_width * u) ** 2
	root = numpy.sqrt(numpy.abs(argument))
	value = numpy.where(argument > 0, numpy.sinh(root), numpy.sin(root)) / root
	return value / (numpy.sinh(beta) / beta)

def __insert(operation, slices, transforms, **arguments):
	"""Insert slices into zero accumulators with one of the insertions."""
	n = slices.shape[-2]
	accumulators = __setup_accumulators(n)
	radial = rexlib.from_dlpack(numpy.ones(n // 2 + 1))
	window = rexlib.em.GriddingWindow.linear()
	if operation == "weighted":
		spectrum_weights = numpy.full((n, n // 2 + 1), 0.25)
		return rexlib.em.insert_weighted_slices(
			*accumulators,
			slices,
			rexlib.from_dlpack(spectrum_weights),
			transforms,
			radial,
			window,
			**arguments
		)
	if operation == "ctf":
		ctf = numpy.array([15000, 14000, 0.5, 0], dtype=numpy.float64)
		return rexlib.em.insert_ctf_slices(
			*accumulators,
			slices,
			transforms,
			rexlib.from_dlpack(ctf),
			radial,
			window,
			rexlib.em.CtfOptics(300, 2.7, 0.1),
			1.5,
			**arguments
		)
	return rexlib.em.insert_slices(
		*accumulators, slices, transforms, radial, window, **arguments
	)

def __setup_accumulators(n):
	shape = (n, n, n // 2 + 1)
	return (
		rexlib.from_dlpack(numpy.zeros(shape, dtype=numpy.complex128)),
		rexlib.from_dlpack(numpy.zeros(shape)),
	)

@pytest.fixture
def __setup_context():
	catalog = rexlib.ServiceCatalog()
	devices = rexlib.hardware.get_device_service(catalog)
	session = devices.create_device_session(
		rexlib.hardware.DeviceIndex('cpu', 0)
	)
	device_context = rexlib.hardware.DeviceContext(session)
	program_service = rexlib.dispatch.get_program_service(catalog)
	dispatcher = rexlib.dispatch.make_eager_dispatcher(program_service)
	return rexlib.dispatch.ExecutionContext(device_context, dispatcher)
