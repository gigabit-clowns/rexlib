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
@pytest.mark.parametrize("n", [1, 2, 3, 8, 9, 32])
@pytest.mark.parametrize(
	("data_type", "dtype"),
	[
		(rexlib.NumericalType.float32, numpy.float32),
		(rexlib.NumericalType.float64, numpy.float64),
	]
)
def test_half_spectrum_radial_count_counts_the_full_spectrum(
	rank, n, data_type, dtype, __setup_context
):
	result = __count(rank)(n, data_type, context=__setup_context)

	assert isinstance(result, rexlib.Array)
	values = numpy.asarray(result)
	assert values.dtype == dtype
	assert numpy.array_equal(values, __reference_count(rank, n))

@pytest.mark.parametrize("n", [8, 9])
def test_half_spectrum_radial_count_counts_what_correlate_ctf_slices_adds(
	n, __setup_context
):
	# A constant spectrum of 1 seen through a CTF of modulus 1: the power
	# of a shell is the number of frequencies the correlation adds.
	shells = n // 2 + 1
	ones = numpy.ones((n, n, shells), dtype=numpy.complex128)
	zeros = rexlib.from_dlpack(numpy.zeros(shells))
	_, power = rexlib.em.correlate_ctf_slices(
		zeros,
		zeros,
		rexlib.from_dlpack(ones[0]),
		rexlib.from_dlpack(ones),
		rexlib.from_dlpack(numpy.eye(3, 4)),
		rexlib.from_dlpack(numpy.zeros(2)),
		rexlib.from_dlpack(numpy.array([0.0, 0.0, 0.0, numpy.pi / 2])),
		rexlib.from_dlpack(numpy.array(1.0)),
		rexlib.from_dlpack(numpy.ones(shells)),
		rexlib.em.GriddingWindow.linear(),
		rexlib.em.CtfOptics(300, 0, 0),
		1.0,
		__setup_context
	)

	count = numpy.asarray(
		rexlib.em.half_spectrum_radial_count_2d(
			n, rexlib.NumericalType.float64, context=__setup_context
		)
	)

	summed = numpy.asarray(power)
	assert numpy.allclose(summed[:-1], count[:-1])
	if n % 2 == 0:
		assert summed[-1] < count[-1] - 1
	else:
		assert numpy.allclose(summed[-1], count[-1])

@pytest.mark.parametrize("rank", [2, 3])
def test_half_spectrum_radial_count_writes_into_out(rank, __setup_context):
	memory = numpy.zeros(5)

	__count(rank)(
		8,
		rexlib.NumericalType.float64,
		affinity=rexlib.hardware.MemoryResourceAffinity.host,
		context=__setup_context,
		out=rexlib.from_dlpack(memory)
	)

	assert numpy.array_equal(memory, __reference_count(rank, 8))

def test_half_spectrum_radial_count_uses_the_active_context():
	with rexlib.device("cpu"):
		image = rexlib.em.half_spectrum_radial_count_2d(
			extent=3, data_type=rexlib.NumericalType.float32
		)
		volume = rexlib.em.half_spectrum_radial_count_3d(
			extent=3, data_type=rexlib.NumericalType.float32
		)

	assert numpy.array_equal(numpy.asarray(image), [1, 8])
	assert numpy.array_equal(numpy.asarray(volume), [1, 18])

@pytest.mark.parametrize("rank", [2, 3])
@pytest.mark.parametrize(
	("extent", "data_type"),
	[
		(0, rexlib.NumericalType.float32),
		(8, rexlib.NumericalType.int64),
		(8, rexlib.NumericalType.float16),
	]
)
def test_half_spectrum_radial_count_rejects_an_extent_or_a_type(
	rank, extent, data_type, __setup_context
):
	with pytest.raises(ValueError):
		__count(rank)(extent, data_type, context=__setup_context)

@pytest.mark.parametrize("rank", [2, 3])
@pytest.mark.parametrize("n", [1, 8, 9])
@pytest.mark.parametrize("dtype", [numpy.complex64, numpy.complex128])
def test_half_spectrum_radial_power_matches_a_reference(
	rank, n, dtype, __setup_context
):
	rng = numpy.random.default_rng(31)
	shape = (2, *__half_spectrum_shape(rank, n))
	spectrum = (rng.normal(size=shape) + 1j * rng.normal(size=shape)).astype(
		dtype
	)

	result = __power(rank)(rexlib.from_dlpack(spectrum), __setup_context)

	assert isinstance(result, rexlib.Array)
	values = numpy.asarray(result)
	assert values.dtype == spectrum.real.dtype
	assert values.shape == (2, n // 2 + 1)
	wide = spectrum.astype(numpy.complex128)
	expected = [
		__reference_average(element.real**2 + element.imag**2, n)
		for element in wide
	]
	tolerance = 1e-7 if dtype == numpy.complex64 else 1e-12
	assert numpy.allclose(values, expected, rtol=tolerance, atol=0)

@pytest.mark.parametrize("rank", [2, 3])
def test_half_spectrum_radial_power_is_the_power_of_a_random_signal(
	rank, __setup_context
):
	n = 9
	signal = numpy.random.default_rng(37).normal(size=(n,) * rank)
	spectrum = numpy.fft.rfftn(signal)

	result = __power(rank)(rexlib.from_dlpack(spectrum), __setup_context)

	# Every frequency of the full spectrum, each once.
	full = numpy.abs(numpy.fft.fftn(signal)) ** 2
	axes = numpy.meshgrid(*[numpy.fft.fftfreq(n) * n] * rank, indexing="ij")
	radius = numpy.sqrt(sum(axis**2 for axis in axes))
	shells = numpy.floor(radius + 0.5).astype(numpy.int64)
	expected = [full[shells == shell].mean() for shell in range(n // 2 + 1)]
	assert numpy.allclose(numpy.asarray(result), expected, rtol=1e-12, atol=0)

@pytest.mark.parametrize("rank", [2, 3])
def test_half_spectrum_radial_power_writes_into_out(rank, __setup_context):
	n = 8
	spectrum = numpy.full(
		__half_spectrum_shape(rank, n), 3 - 4j, dtype=numpy.complex64
	)
	memory = numpy.zeros(n // 2 + 1, dtype=numpy.float32)

	__power(rank)(
		spectrum=rexlib.from_dlpack(spectrum),
		context=__setup_context,
		out=rexlib.from_dlpack(memory)
	)

	assert numpy.array_equal(memory, numpy.full(n // 2 + 1, 25))

def test_half_spectrum_radial_power_uses_the_active_context():
	spectrum = numpy.full((4, 3), 2j, dtype=numpy.complex128)

	with rexlib.device("cpu"):
		power = rexlib.em.half_spectrum_radial_power_2d(
			rexlib.from_dlpack(spectrum)
		)

	assert numpy.array_equal(numpy.asarray(power), numpy.full(3, 4.0))

@pytest.mark.parametrize(
	"spectrum",
	[
		numpy.zeros((8, 8), dtype=numpy.complex128),
		numpy.zeros((8, 7, 5), dtype=numpy.complex128),
		numpy.zeros((8, 8, 5)),
	]
)
@pytest.mark.parametrize("rank", [2, 3])
def test_half_spectrum_radial_power_rejects_what_is_not_a_half_spectrum(
	rank, spectrum, __setup_context
):
	power = __power(rank)

	with pytest.raises(ValueError):
		power(rexlib.from_dlpack(spectrum), __setup_context)

@pytest.mark.parametrize("rank", [2, 3])
@pytest.mark.parametrize("n", [1, 8, 9])
@pytest.mark.parametrize("dtype", [numpy.complex64, numpy.complex128])
def test_half_spectra_are_compared_over_the_shells_of_their_full_spectra(
	rank, n, dtype, __setup_context
):
	rng = numpy.random.default_rng(41)
	a_signal = rng.normal(size=(n,) * rank)
	b_signal = a_signal + rng.normal(size=(n,) * rank)
	a, b = (
		numpy.fft.rfftn(signal).astype(dtype)
		for signal in (a_signal, b_signal)
	)

	power = __cross_power(rank)(
		rexlib.from_dlpack(a), rexlib.from_dlpack(b), __setup_context
	)
	correlation = __correlation(rank)(
		rexlib.from_dlpack(a), rexlib.from_dlpack(b), __setup_context
	)

	# Every frequency of the full spectra, each once.
	a_full, b_full = numpy.fft.fftn(a_signal), numpy.fft.fftn(b_signal)
	axes = numpy.meshgrid(*[numpy.fft.fftfreq(n) * n] * rank, indexing="ij")
	radius = numpy.sqrt(sum(axis**2 for axis in axes))
	shells = numpy.floor(radius + 0.5).astype(numpy.int64)
	expected_power = []
	expected_correlation = []
	for shell in range(n // 2 + 1):
		x, y = a_full[shells == shell], b_full[shells == shell]
		product = numpy.vdot(x, y)
		norms = numpy.linalg.norm(x) * numpy.linalg.norm(y)
		assert abs(product.imag) < 1e-10 * norms
		expected_power.append(product.real / x.size)
		expected_correlation.append(product.real / norms)
	tolerance = 1e-5 if dtype == numpy.complex64 else 1e-11
	for result, expected in (
		(power, expected_power), (correlation, expected_correlation)
	):
		assert isinstance(result, rexlib.Array)
		values = numpy.asarray(result)
		assert values.dtype == a.real.dtype
		assert values.shape == (n // 2 + 1,)
		assert numpy.allclose(values, expected, rtol=tolerance, atol=tolerance)

@pytest.mark.parametrize("rank", [2, 3])
def test_half_spectrum_radial_correlation_is_made_of_the_powers(
	rank, __setup_context
):
	rng = numpy.random.default_rng(43)
	core = __half_spectrum_shape(rank, 12)
	a = __random_spectrum(rng, (2, 1, *core))
	b = __random_spectrum(rng, (3, *core))
	a_array, b_array = rexlib.from_dlpack(a), rexlib.from_dlpack(b)

	correlation = __correlation(rank)(a_array, b_array, __setup_context)

	values = numpy.asarray(correlation)
	assert values.shape == (2, 3, 7)
	cross_power = numpy.asarray(
		__cross_power(rank)(a_array, b_array, __setup_context)
	)
	a_power = numpy.asarray(__power(rank)(a_array, __setup_context))
	b_power = numpy.asarray(__power(rank)(b_array, __setup_context))
	expected = cross_power / numpy.sqrt(a_power * b_power)
	assert numpy.allclose(values, expected, rtol=0, atol=1e-14)

@pytest.mark.parametrize("rank", [2, 3])
def test_half_spectrum_radial_comparisons_write_into_out(rank, __setup_context):
	shape = __half_spectrum_shape(rank, 8)
	a = rexlib.from_dlpack(numpy.full(shape, 3 + 4j, dtype=numpy.complex64))
	b = rexlib.from_dlpack(numpy.full(shape, 5, dtype=numpy.complex64))
	memory = numpy.zeros((2, 5), dtype=numpy.float32)

	__cross_power(rank)(
		a=a, b=b, context=__setup_context, out=rexlib.from_dlpack(memory[0])
	)
	__correlation(rank)(
		a=a, b=b, context=__setup_context, out=rexlib.from_dlpack(memory[1])
	)

	assert numpy.array_equal(memory[0], numpy.full(5, 15))
	assert numpy.allclose(memory[1], 0.6)

def test_half_spectrum_radial_comparisons_use_the_active_context():
	spectrum = rexlib.from_dlpack(numpy.full((4, 3), 2j))

	with rexlib.device("cpu"):
		power = rexlib.em.half_spectrum_radial_cross_power_2d(
			spectrum, spectrum
		)
		correlation = rexlib.em.half_spectrum_radial_correlation_2d(
			spectrum, spectrum
		)

	assert numpy.array_equal(numpy.asarray(power), numpy.full(3, 4.0))
	assert numpy.allclose(numpy.asarray(correlation), 1, rtol=1e-15)

@pytest.mark.parametrize(
	"other",
	[
		numpy.zeros((9, 5), dtype=numpy.complex128),
		numpy.zeros((1, 1), dtype=numpy.complex128),
		numpy.zeros((8, 5), dtype=numpy.complex64),
		numpy.zeros((8, 5)),
	]
)
def test_half_spectrum_radial_comparisons_reject_different_spectra(
	other, __setup_context
):
	spectrum = rexlib.from_dlpack(numpy.zeros((8, 5), dtype=numpy.complex128))

	for compare in (__cross_power(2), __correlation(2)):
		with pytest.raises(ValueError):
			compare(spectrum, rexlib.from_dlpack(other), __setup_context)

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

@pytest.mark.parametrize(
	("n", "m"),
	[
		(8, 6), (8, 5), (7, 4), (7, 5), (6, 8), (5, 8), (6, 9), (5, 9),
		(8, 8), (7, 7), (1, 4), (4, 1),
	]
)
@pytest.mark.parametrize("dtype", [numpy.complex64, numpy.complex128])
def test_resize_half_spectrum_2d_matches_a_reference(
	n, m, dtype, __setup_context
):
	spectrum = __random_half_spectrum((2, 3), n, dtype, seed=19)

	result = rexlib.em.resize_half_spectrum_2d(
		rexlib.from_dlpack(spectrum), m, __setup_context
	)

	assert isinstance(result, rexlib.Array)
	values = numpy.asarray(result)
	assert values.dtype == dtype
	assert values.shape == (2, 3, m, m // 2 + 1)
	assert numpy.array_equal(values, __reference_resize(spectrum, m))

@pytest.mark.parametrize(("n", "m"), [(16, 8), (15, 9), (8, 16), (9, 14)])
def test_resize_half_spectrum_2d_resamples_a_band_limited_image(
	n, m, __setup_context
):
	result = rexlib.em.resize_half_spectrum_2d(
		rexlib.from_dlpack(numpy.fft.rfft2(__band_limited_image(n))),
		m,
		__setup_context
	)

	resampled = numpy.fft.irfft2(
		numpy.asarray(result) * (m / n) ** 2, s=(m, m)
	)
	assert numpy.allclose(resampled, __band_limited_image(m))

def test_resize_half_spectrum_2d_writes_into_out(__setup_context):
	spectrum = __random_half_spectrum((), 8, numpy.complex128, seed=23)
	memory = numpy.ones((6, 4), dtype=numpy.complex128)

	rexlib.em.resize_half_spectrum_2d(
		rexlib.from_dlpack(spectrum),
		6,
		__setup_context,
		out=rexlib.from_dlpack(memory)
	)

	assert numpy.array_equal(memory, __reference_resize(spectrum, 6))

def test_resize_half_spectrum_2d_uses_the_active_context():
	spectrum = __random_half_spectrum((), 4, numpy.complex128, seed=29)

	with rexlib.device("cpu"):
		result = rexlib.em.resize_half_spectrum_2d(
			spectrum=rexlib.from_dlpack(spectrum), extent=7
		)

	assert numpy.array_equal(
		numpy.asarray(result), __reference_resize(spectrum, 7)
	)

@pytest.mark.parametrize(
	("spectrum", "extent"),
	[
		(numpy.zeros((8, 5), dtype=numpy.complex128), 0),
		(numpy.zeros((8, 8), dtype=numpy.complex128), 6),
		(numpy.zeros(5, dtype=numpy.complex128), 6),
		(numpy.zeros((8, 5)), 6),
	]
)
def test_resize_half_spectrum_2d_rejects_mismatched_arguments(
	spectrum, extent, __setup_context
):
	with pytest.raises(ValueError):
		rexlib.em.resize_half_spectrum_2d(
			rexlib.from_dlpack(spectrum), extent, __setup_context
		)

@pytest.mark.parametrize(
	("n", "m"),
	[(8, 6), (8, 5), (7, 4), (7, 5), (6, 8), (5, 9), (8, 8), (1, 4), (4, 1)]
)
@pytest.mark.parametrize("dtype", [numpy.complex64, numpy.complex128])
def test_resize_half_spectrum_3d_matches_a_reference(
	n, m, dtype, __setup_context
):
	spectrum = __random_half_spectrum((2, n), n, dtype, seed=31)

	result = rexlib.em.resize_half_spectrum_3d(
		rexlib.from_dlpack(spectrum), m, __setup_context
	)

	assert isinstance(result, rexlib.Array)
	values = numpy.asarray(result)
	assert values.dtype == dtype
	assert values.shape == (2, m, m, m // 2 + 1)
	assert numpy.array_equal(values, __reference_resize_volume(spectrum, m))

@pytest.mark.parametrize(("n", "m"), [(16, 8), (15, 9), (8, 16), (9, 14)])
def test_resize_half_spectrum_3d_resamples_a_band_limited_volume(
	n, m, __setup_context
):
	result = rexlib.em.resize_half_spectrum_3d(
		rexlib.from_dlpack(numpy.fft.rfftn(__band_limited_volume(n))),
		m,
		__setup_context
	)

	resampled = numpy.fft.irfftn(
		numpy.asarray(result) * (m / n) ** 3, s=(m, m, m), axes=(0, 1, 2)
	)
	assert numpy.allclose(resampled, __band_limited_volume(m))

def test_resize_half_spectrum_3d_writes_into_out(__setup_context):
	spectrum = __random_half_spectrum((8,), 8, numpy.complex128, seed=37)
	memory = numpy.ones((6, 6, 4), dtype=numpy.complex128)

	rexlib.em.resize_half_spectrum_3d(
		rexlib.from_dlpack(spectrum),
		6,
		__setup_context,
		out=rexlib.from_dlpack(memory)
	)

	assert numpy.array_equal(memory, __reference_resize_volume(spectrum, 6))

def test_resize_half_spectrum_3d_uses_the_active_context():
	spectrum = __random_half_spectrum((4,), 4, numpy.complex128, seed=41)

	with rexlib.device("cpu"):
		result = rexlib.em.resize_half_spectrum_3d(
			spectrum=rexlib.from_dlpack(spectrum), extent=7
		)

	assert numpy.array_equal(
		numpy.asarray(result), __reference_resize_volume(spectrum, 7)
	)

@pytest.mark.parametrize(
	("spectrum", "extent"),
	[
		(numpy.zeros((8, 8, 5), dtype=numpy.complex128), 0),
		(numpy.zeros((8, 7, 5), dtype=numpy.complex128), 6),
		(numpy.zeros((8, 5), dtype=numpy.complex128), 6),
		(numpy.zeros((8, 8, 5)), 6),
	]
)
def test_resize_half_spectrum_3d_rejects_mismatched_arguments(
	spectrum, extent, __setup_context
):
	with pytest.raises(ValueError):
		rexlib.em.resize_half_spectrum_3d(
			rexlib.from_dlpack(spectrum), extent, __setup_context
		)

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

def __count(rank):
	return {
		2: rexlib.em.half_spectrum_radial_count_2d,
		3: rexlib.em.half_spectrum_radial_count_3d,
	}[rank]

def __power(rank):
	return {
		2: rexlib.em.half_spectrum_radial_power_2d,
		3: rexlib.em.half_spectrum_radial_power_3d,
	}[rank]

def __cross_power(rank):
	return {
		2: rexlib.em.half_spectrum_radial_cross_power_2d,
		3: rexlib.em.half_spectrum_radial_cross_power_3d,
	}[rank]

def __correlation(rank):
	return {
		2: rexlib.em.half_spectrum_radial_correlation_2d,
		3: rexlib.em.half_spectrum_radial_correlation_3d,
	}[rank]

def __random_spectrum(rng, shape):
	return rng.normal(size=shape) + 1j * rng.normal(size=shape)

def __spread(rank):
	return {
		2: rexlib.em.radial_half_spectrum_2d,
		3: rexlib.em.radial_half_spectrum_3d,
	}[rank]

def __half_spectrum_shape(rank, n):
	return (n,) * (rank - 1) + (n // 2 + 1,)

def __random_half_spectrum(batch, n, dtype, seed):
	rng = numpy.random.default_rng(seed)
	shape = (*batch, n, n // 2 + 1)
	values = rng.uniform(size=shape) + 1j * rng.uniform(size=shape)
	return values.astype(dtype)

def __signed_frequencies(n):
	return numpy.rint(numpy.fft.fftfreq(n) * n).astype(numpy.int64)

def __reference_resize(spectrum, m):
	n = spectrum.shape[-2]
	k_y = __signed_frequencies(m)
	k_y = k_y[(k_y >= -(n // 2)) & (k_y <= (n - 1) // 2)]
	k_x = numpy.arange(min(m, n) // 2 + 1)
	resized = numpy.zeros(
		(*spectrum.shape[:-2], m, m // 2 + 1), dtype=spectrum.dtype
	)
	# A negative frequency indexes its row from the end in both arrays.
	resized[..., k_y[:, None], k_x] = spectrum[..., k_y[:, None], k_x]
	return resized

def __reference_resize_volume(spectrum, m):
	n = spectrum.shape[-2]
	k = __signed_frequencies(m)
	k = k[(k >= -(n // 2)) & (k <= (n - 1) // 2)]
	k_x = numpy.arange(min(m, n) // 2 + 1)
	resized = numpy.zeros(
		(*spectrum.shape[:-3], m, m, m // 2 + 1), dtype=spectrum.dtype
	)
	index = (..., k[:, None, None], k[:, None], k_x)
	resized[index] = spectrum[index]
	return resized

def __band_limited_image(n):
	v, u = numpy.meshgrid(
		numpy.arange(n) / n, numpy.arange(n) / n, indexing="ij"
	)
	turn = 2 * numpy.pi
	return (
		1.5
		+ 2.0 * numpy.cos(turn * u)
		+ 0.5 * numpy.cos(turn * (3 * u - 2 * v) + 0.3)
		- 1.25 * numpy.sin(turn * (2 * u + 3 * v))
		+ 0.75 * numpy.cos(turn * -3 * v + 1.1)
	)

def __band_limited_volume(n):
	angle = 2 * numpy.pi * numpy.arange(n)[:, None, None] / n
	along_z = 1 + numpy.sin(3 * angle) + 0.5 * numpy.cos(angle)
	return along_z * __band_limited_image(n)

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

def __reference_count(rank, n):
	axes = [numpy.fft.fftfreq(n) * n] * rank
	grids = numpy.meshgrid(*axes, indexing="ij")
	radius = numpy.sqrt(sum(grid**2 for grid in grids))
	shells = numpy.floor(radius + 0.5).astype(numpy.int64)
	return numpy.bincount(shells.ravel())[:n // 2 + 1]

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
