# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

@pytest.mark.parametrize("rank", [2, 3])
@pytest.mark.parametrize("n", [1, 8, 9])
@pytest.mark.parametrize("dtype", [numpy.float32, numpy.float64])
def test_half_spectrum_radial_average_matches_a_reference(
	rank, n, dtype, __setup_context
):
	spectrum = numpy.random.default_rng(3).uniform(
		size=(2, *__half_spectrum_shape(rank, n))
	).astype(dtype)

	result = __average(rank)(rexlib.from_dlpack(spectrum), __setup_context)

	assert isinstance(result, rexlib.Array)
	values = numpy.asarray(result)
	assert values.dtype == dtype
	assert values.shape == (2, n // 2 + 1)
	expected = [__reference_average(element, n) for element in spectrum]
	tolerance = 1e-5 if dtype == numpy.float32 else 1e-12
	assert numpy.allclose(values, expected, rtol=tolerance, atol=0)

@pytest.mark.parametrize("rank", [2, 3])
@pytest.mark.parametrize("n", [1, 8, 9])
def test_radial_half_spectrum_matches_a_reference(rank, n, __setup_context):
	profiles = numpy.arange(2 * (n // 2 + 1), dtype=numpy.float64).reshape(
		2, n // 2 + 1
	) + 1

	result = __spread(rank)(
		rexlib.from_dlpack(profiles), n, __setup_context
	)

	values = numpy.asarray(result)
	assert values.shape == (2, *__half_spectrum_shape(rank, n))
	shells = __shells(rank, n)
	for profile, spectrum in zip(profiles, values, strict=True):
		inside = shells <= n // 2
		assert numpy.array_equal(spectrum[inside], profile[shells[inside]])
		assert numpy.all(spectrum[~inside] == 0)

@pytest.mark.parametrize("rank", [2, 3])
def test_radial_half_spectrum_and_the_average_are_inverse(
	rank, __setup_context
):
	profile = numpy.random.default_rng(5).uniform(size=9)

	spectrum = __spread(rank)(rexlib.from_dlpack(profile), 16, __setup_context)
	average = __average(rank)(spectrum, __setup_context)

	assert numpy.allclose(numpy.asarray(average), profile, rtol=1e-12, atol=0)

@pytest.mark.parametrize("rank", [2, 3])
def test_radial_operations_write_into_out(rank, __setup_context):
	n = 8
	shape = __half_spectrum_shape(rank, n)
	spectrum = numpy.random.default_rng(7).uniform(size=shape)
	average_memory = numpy.zeros(n // 2 + 1)
	spectrum_memory = numpy.zeros(shape)

	__average(rank)(
		rexlib.from_dlpack(spectrum),
		__setup_context,
		out=rexlib.from_dlpack(average_memory)
	)
	__spread(rank)(
		rexlib.from_dlpack(average_memory),
		n,
		__setup_context,
		out=rexlib.from_dlpack(spectrum_memory)
	)

	shells = __shells(rank, n)
	expected = numpy.where(
		shells <= n // 2, average_memory[shells.clip(max=n // 2)], 0
	)
	assert numpy.allclose(average_memory, __reference_average(spectrum, n))
	assert numpy.array_equal(spectrum_memory, expected)

def test_radial_operations_use_the_active_context():
	with rexlib.device("cpu"):
		average = rexlib.em.half_spectrum_radial_average_3d(
			rexlib.from_dlpack(numpy.ones((4, 4, 3)))
		)
		spectrum = rexlib.em.radial_half_spectrum_2d(average, 4)

	assert numpy.array_equal(numpy.asarray(average), numpy.ones(3))
	assert numpy.asarray(spectrum).shape == (4, 3)

def test_radial_operations_take_keyword_arguments(__setup_context):
	profile = rexlib.from_dlpack(numpy.ones(5))

	spectrum = rexlib.em.radial_half_spectrum_3d(
		profile=profile, extent=8, context=__setup_context
	)
	average = rexlib.em.half_spectrum_radial_average_3d(
		spectrum=spectrum, context=__setup_context
	)

	assert numpy.array_equal(numpy.asarray(average), numpy.ones(5))

@pytest.mark.parametrize(
	("rank", "shape"), [(2, (8, 8)), (2, (8, 7, 5)), (3, (8, 7, 5))]
)
def test_half_spectrum_radial_average_rejects_what_is_not_a_half_spectrum(
	rank, shape, __setup_context
):
	spectrum = rexlib.from_dlpack(numpy.zeros(shape))
	average = __average(rank)

	with pytest.raises(ValueError):
		average(spectrum, __setup_context)

@pytest.mark.parametrize(
	("extent", "length"), [(0, 1), (8, 4), (8, 6)]
)
def test_radial_half_spectrum_rejects_a_mismatched_profile(
	extent, length, __setup_context
):
	profile = rexlib.from_dlpack(numpy.zeros(length))

	with pytest.raises(ValueError):
		rexlib.em.radial_half_spectrum_3d(profile, extent, __setup_context)

@pytest.mark.parametrize("n", [1, 8, 9])
@pytest.mark.parametrize("dtype", [numpy.complex64, numpy.complex128])
def test_translate_half_spectrum_2d_matches_a_reference(
	n, dtype, __setup_context
):
	rng = numpy.random.default_rng(11)
	shape = (3, n, n // 2 + 1)
	spectrum = (rng.uniform(size=shape) + 1j * rng.uniform(size=shape)).astype(
		dtype
	)
	shift = rng.uniform(-4, 4, size=(2, 1, 2)).astype(spectrum.real.dtype)

	result = rexlib.em.translate_half_spectrum_2d(
		rexlib.from_dlpack(spectrum), rexlib.from_dlpack(shift), __setup_context
	)

	assert isinstance(result, rexlib.Array)
	values = numpy.asarray(result)
	assert values.dtype == dtype
	assert values.shape == (2, 3, n, n // 2 + 1)
	expected = spectrum * __translation_phase(n, shift)
	tolerance = 1e-5 if dtype == numpy.complex64 else 1e-12
	assert numpy.allclose(values, expected, rtol=tolerance, atol=tolerance)

@pytest.mark.parametrize("n", [8, 9])
def test_translate_half_spectrum_2d_rolls_the_image(n, __setup_context):
	image = numpy.random.default_rng(13).uniform(size=(n, n))
	shift = numpy.array([3.0, -2.0])

	result = rexlib.em.translate_half_spectrum_2d(
		rexlib.from_dlpack(numpy.fft.rfft2(image)),
		rexlib.from_dlpack(shift),
		__setup_context
	)

	moved = numpy.fft.irfft2(numpy.asarray(result), s=(n, n))
	assert numpy.allclose(moved, numpy.roll(image, (-2, 3), axis=(0, 1)))

def test_translate_half_spectrum_2d_writes_into_out(__setup_context):
	image = numpy.random.default_rng(17).uniform(size=(8, 8))
	spectrum = numpy.fft.rfft2(image)
	shift = numpy.array([0.5, 1.5])
	memory = numpy.zeros_like(spectrum)

	rexlib.em.translate_half_spectrum_2d(
		rexlib.from_dlpack(spectrum),
		rexlib.from_dlpack(shift),
		__setup_context,
		out=rexlib.from_dlpack(memory)
	)

	assert numpy.allclose(memory, spectrum * __translation_phase(8, shift))

def test_translate_half_spectrum_2d_uses_the_active_context():
	spectrum = numpy.ones((4, 3), dtype=numpy.complex128)

	with rexlib.device("cpu"):
		result = rexlib.em.translate_half_spectrum_2d(
			spectrum=rexlib.from_dlpack(spectrum),
			shift=rexlib.from_dlpack(numpy.zeros(2))
		)

	assert numpy.array_equal(numpy.asarray(result), spectrum)

@pytest.mark.parametrize(
	("spectrum", "shift"),
	[
		(numpy.zeros((8, 8), dtype=numpy.complex128), numpy.zeros(2)),
		(numpy.zeros((8, 5), dtype=numpy.complex128), numpy.zeros(3)),
		(numpy.zeros((8, 5)), numpy.zeros(2)),
		(
			numpy.zeros((8, 5), dtype=numpy.complex128),
			numpy.zeros(2, dtype=numpy.float32),
		),
	]
)
def test_translate_half_spectrum_2d_rejects_mismatched_arguments(
	spectrum, shift, __setup_context
):
	with pytest.raises(ValueError):
		rexlib.em.translate_half_spectrum_2d(
			rexlib.from_dlpack(spectrum),
			rexlib.from_dlpack(shift),
			__setup_context
		)

def __average(rank):
	return {
		2: rexlib.em.half_spectrum_radial_average_2d,
		3: rexlib.em.half_spectrum_radial_average_3d,
	}[rank]

def __spread(rank):
	return {
		2: rexlib.em.radial_half_spectrum_2d,
		3: rexlib.em.radial_half_spectrum_3d,
	}[rank]

def __half_spectrum_shape(rank, n):
	return (n,) * (rank - 1) + (n // 2 + 1,)

def __translation_phase(n, shift):
	k_y = (numpy.fft.fftfreq(n) * n)[:, None]
	k_x = numpy.fft.rfftfreq(n) * n
	s_x = shift[..., 0, None, None]
	s_y = shift[..., 1, None, None]
	return numpy.exp(-2j * numpy.pi * (k_x * s_x + k_y * s_y) / n)

def __shells(rank, n):
	axes = [numpy.fft.fftfreq(n) * n] * (rank - 1)
	axes.append(numpy.fft.rfftfreq(n) * n)
	grids = numpy.meshgrid(*axes, indexing="ij")
	radius = numpy.sqrt(sum(grid**2 for grid in grids))
	return numpy.floor(radius + 0.5).astype(numpy.int64)

def __reference_average(spectrum, n):
	rank = spectrum.ndim
	shells = __shells(rank, n)
	columns = numpy.arange(n // 2 + 1)
	multiplicity = numpy.where((columns == 0) | (2 * columns == n), 1.0, 2.0)
	weights = numpy.broadcast_to(multiplicity, spectrum.shape)
	inside = shells <= n // 2
	sums = numpy.bincount(
		shells[inside],
		weights=(weights * spectrum.astype(numpy.float64))[inside],
		minlength=n // 2 + 1
	)
	counts = numpy.bincount(
		shells[inside], weights=weights[inside], minlength=n // 2 + 1
	)
	return sums / counts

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
