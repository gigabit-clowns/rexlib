# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

PIXEL_SIZE = 1.5

SKEWED = numpy.array(
	[
		[0.62, -0.71, 0.48, 1.3],
		[0.55, 0.83, -0.21, -0.7],
		[-0.37, 0.12, 0.94, 0.0],
	]
)

@pytest.mark.parametrize("n", [7, 8])
@pytest.mark.parametrize("dtype", [numpy.float32, numpy.float64])
def test_match_ctf_slices_scores_as_its_constituents(
	n, dtype, __setup_context
):
	operands = __setup_operands(n, dtype)
	log_prior = numpy.random.default_rng(1).normal(size=(2, 3, 2)).astype(dtype)

	result = __match(log_prior, operands, __setup_context)

	assert isinstance(result, rexlib.Array)
	values = numpy.asarray(result)
	assert values.dtype == dtype
	assert values.shape == (2, 3, 2)
	expected = log_prior + __scores(n, operands, __setup_context)
	tolerance = 1e-3 if dtype == numpy.float32 else 1e-9
	assert numpy.allclose(values, expected, rtol=tolerance, atol=tolerance)

def test_match_ctf_slices_sums_the_axes_the_prior_lacks(__setup_context):
	n = 8
	operands = __setup_operands(n, numpy.float64)
	log_prior = numpy.array([[0.5], [-1.0], [2.0]])

	result = __match(log_prior, operands, __setup_context)

	scores = __scores(n, operands, __setup_context)
	expected = log_prior + scores.sum(axis=(0, 2))[:, None]
	assert numpy.asarray(result).shape == (3, 1)
	assert numpy.allclose(numpy.asarray(result), expected)

def test_match_ctf_slices_leaves_a_masked_hypothesis(__setup_context):
	n = 7
	operands = __setup_operands(n, numpy.float64)
	log_prior = numpy.zeros((2, 3, 2))
	scored = numpy.asarray(__match(log_prior, operands, __setup_context))
	masked_prior = log_prior.copy()
	masked_prior[1, 2, 0] = -numpy.inf
	masked_prior[0, :, 1] = -numpy.inf

	result = numpy.asarray(__match(masked_prior, operands, __setup_context))

	masked = numpy.isneginf(masked_prior)
	assert numpy.all(numpy.isneginf(result[masked]))
	assert numpy.array_equal(result[~masked], scored[~masked])

def test_match_ctf_slices_updates_the_prior_in_place(__setup_context):
	n = 8
	operands = __setup_operands(n, numpy.float64)
	memory = numpy.full((2, 3, 2), 0.25)
	expected = numpy.asarray(__match(memory.copy(), operands, __setup_context))
	log_prior = rexlib.from_dlpack(memory)

	__match(log_prior, operands, __setup_context, out=log_prior)

	assert numpy.array_equal(memory, expected)

def test_match_ctf_slices_uses_the_active_context():
	n = 4
	images = numpy.ones((n, n // 2 + 1), dtype=numpy.complex128)
	volumes = numpy.zeros((n, n, n // 2 + 1), dtype=numpy.complex128)

	with rexlib.device("cpu"):
		result = rexlib.em.match_ctf_slices(
			log_prior=rexlib.from_dlpack(numpy.array(3.0)),
			images=rexlib.from_dlpack(images),
			volumes=rexlib.from_dlpack(volumes),
			transforms=rexlib.from_dlpack(SKEWED.copy()),
			shifts=rexlib.from_dlpack(numpy.zeros(2)),
			ctf=rexlib.from_dlpack(numpy.array([15000.0, 15000.0, 0.0, 0.0])),
			radial_weights=rexlib.from_dlpack(numpy.ones(n // 2 + 1)),
			window=rexlib.em.GriddingWindow.linear(),
			optics=__setup_optics(),
			pixel_size=PIXEL_SIZE
		)

	assert numpy.asarray(result) == 3.0

@pytest.mark.parametrize(
	("name", "value"),
	[
		("images", numpy.zeros((8, 4), dtype=numpy.complex128)),
		("volumes", numpy.zeros((16, 12, 9), dtype=numpy.complex128)),
		("transforms", numpy.zeros((4, 4))),
		("shifts", numpy.zeros(3)),
		("ctf", numpy.zeros(3)),
		("radial_weights", numpy.zeros(4)),
		("shifts", numpy.zeros(2, dtype=numpy.float32)),
		("images", numpy.zeros((8, 5))),
		("pixel_size", 0.0),
	]
)
def test_match_ctf_slices_rejects_mismatched_arguments(
	name, value, __setup_context
):
	arguments = {
		"log_prior": numpy.zeros(2),
		"images": numpy.zeros((8, 5), dtype=numpy.complex128),
		"volumes": numpy.zeros((16, 16, 9), dtype=numpy.complex128),
		"transforms": numpy.zeros((3, 4)),
		"shifts": numpy.zeros((2, 2)),
		"ctf": numpy.zeros(4),
		"radial_weights": numpy.zeros(5),
		"pixel_size": PIXEL_SIZE,
	}
	arguments[name] = value
	pixel_size = arguments.pop("pixel_size")
	operands = [rexlib.from_dlpack(array) for array in arguments.values()]
	window = rexlib.em.GriddingWindow.linear()
	optics = __setup_optics()

	with pytest.raises(ValueError):
		rexlib.em.match_ctf_slices(
			*operands, window, optics, pixel_size, __setup_context
		)

def __setup_operands(n, dtype):
	"""Two images, three transforms and two shifts, as NumPy arrays.

	The batch axes of the hypotheses are (image, transform, shift).
	"""
	rng = numpy.random.default_rng(2)
	complex_dtype = numpy.result_type(dtype, numpy.complex64)
	transforms = numpy.stack([SKEWED, SKEWED[[1, 0, 2]], SKEWED[[2, 1, 0]]])
	radial = rng.uniform(0.5, 1.5, size=n // 2 + 1)
	radial[2] = 0
	return {
		"images": numpy.fft.rfft2(rng.normal(size=(2, 1, 1, n, n))).astype(
			complex_dtype
		),
		"volumes": numpy.fft.rfftn(rng.normal(size=(2 * n,) * 3)).astype(
			complex_dtype
		),
		"transforms": transforms[:, None].astype(dtype),
		"shifts": numpy.array([[0.5, -1.25], [-2.0, 0.75]], dtype=dtype),
		"ctf": numpy.array(
			[[18000, 12000, 0.6, 0], [9000, 15000, -1.2, 0.3]], dtype=dtype
		)[:, None, None],
		"radial_weights": radial.astype(dtype),
	}

def __setup_optics():
	return rexlib.em.CtfOptics(300, 2.7, 0.1)

def __match(log_prior, operands, context, out=None):
	if not isinstance(log_prior, rexlib.Array):
		log_prior = rexlib.from_dlpack(log_prior)
	return rexlib.em.match_ctf_slices(
		log_prior,
		*(rexlib.from_dlpack(array) for array in operands.values()),
		rexlib.em.GriddingWindow.linear(),
		__setup_optics(),
		PIXEL_SIZE,
		context,
		out=out
	)

def __scores(n, operands, context):
	"""The score of every hypothesis, from extract_slices and ctf_2d.

	Computed in double precision, of shape (image, transform, shift).
	"""
	moved = numpy.broadcast_to(
		operands["transforms"].astype(numpy.float64), (3, 2, 3, 4)
	).copy()
	moved[..., :2, 3] += operands["shifts"]
	slices = numpy.asarray(rexlib.em.extract_slices(
		rexlib.from_dlpack(operands["volumes"].astype(numpy.complex128)),
		rexlib.from_dlpack(moved),
		rexlib.from_dlpack(numpy.ones(n // 2 + 1)),
		n,
		rexlib.em.GriddingWindow.linear(),
		context
	))
	ctf = numpy.asarray(rexlib.em.ctf_2d(
		rexlib.from_dlpack(operands["ctf"].astype(numpy.float64)),
		n,
		__setup_optics(),
		PIXEL_SIZE,
		context
	))

	k_y = (numpy.fft.fftfreq(n) * n)[:, None]
	k_x = numpy.fft.rfftfreq(n) * n
	shell = numpy.floor(numpy.hypot(k_x, k_y) + 0.5).astype(int)
	weights = numpy.where(
		shell <= n // 2,
		operands["radial_weights"][numpy.minimum(shell, n // 2)],
		0
	) * numpy.where(k_x == 0, 1, 2)

	# The slices broadcast to (image, transform, shift) with the images
	# and the CTFs.
	projections = ctf * slices
	images = operands["images"].astype(numpy.complex128)
	terms = (
		2 * (numpy.conj(projections) * images).real
		- numpy.abs(projections) ** 2
	)
	return numpy.sum(weights * terms, axis=(-2, -1))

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
