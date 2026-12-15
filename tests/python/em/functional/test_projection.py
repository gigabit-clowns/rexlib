# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

IDENTITY = numpy.array(
	[[1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 1, 0]], dtype=numpy.float64
)

SKEWED = numpy.array(
	[
		[0.62, -0.71, 0.48, 1.3],
		[0.55, 0.83, -0.21, -0.7],
		[-0.37, 0.12, 0.94, 0.0],
	]
)

@pytest.mark.parametrize("n", [7, 8])
def test_extract_slices_gives_the_spectrum_of_a_projection(
	n, __setup_context
):
	volume = numpy.random.default_rng(1).normal(size=(n, n, n))

	slices = rexlib.em.extract_slices(
		rexlib.from_dlpack(numpy.fft.rfftn(volume)),
		rexlib.from_dlpack(IDENTITY.copy()),
		rexlib.from_dlpack(numpy.ones(n // 2 + 1)),
		n,
		rexlib.em.GriddingWindow.nearest(),
		__setup_context
	)

	assert isinstance(slices, rexlib.Array)
	values = numpy.asarray(slices)
	assert values.shape == (n, n // 2 + 1)
	extracted = __extracted(n)
	expected = numpy.fft.rfft2(volume.sum(axis=0))
	assert numpy.allclose(values[extracted], expected[extracted], atol=1e-9)
	assert numpy.all(values[~extracted] == 0)

@pytest.mark.parametrize("dtype", [numpy.complex64, numpy.complex128])
def test_extract_slices_broadcasts_volumes_and_transforms(
	dtype, __setup_context
):
	n = 6
	rng = numpy.random.default_rng(2)
	volumes = numpy.fft.rfftn(
		rng.normal(size=(2, 1, 12, 12, 12)), axes=(-3, -2, -1)
	).astype(dtype)
	real = volumes.real.dtype
	transforms = numpy.stack([IDENTITY, SKEWED, SKEWED[[1, 0, 2]]]).astype(real)
	radial = rng.uniform(size=n // 2 + 1).astype(real)
	window = rexlib.em.GriddingWindow.linear()

	slices = rexlib.em.extract_slices(
		rexlib.from_dlpack(volumes),
		rexlib.from_dlpack(transforms),
		rexlib.from_dlpack(radial),
		n,
		window,
		__setup_context
	)

	values = numpy.asarray(slices)
	assert values.dtype == dtype
	assert values.shape == (2, 3, n, n // 2 + 1)
	for v in range(2):
		for t in range(3):
			single = rexlib.em.extract_slices(
				rexlib.from_dlpack(volumes[v, 0].copy()),
				rexlib.from_dlpack(transforms[t].copy()),
				rexlib.from_dlpack(radial),
				n,
				window,
				__setup_context
			)
			assert numpy.array_equal(values[v, t], numpy.asarray(single))

@pytest.mark.parametrize(("n", "volume_extent"), [(8, 16), (7, 15)])
def test_extract_slices_is_the_adjoint_of_insert_slices(
	n, volume_extent, __setup_context
):
	rng = numpy.random.default_rng(3)
	shape = (volume_extent, volume_extent, volume_extent // 2 + 1)
	volume = numpy.fft.rfftn(rng.normal(size=(volume_extent,) * 3))
	images = numpy.fft.rfft2(rng.normal(size=(2, n, n)))
	transforms = rexlib.from_dlpack(numpy.stack([IDENTITY, SKEWED]))
	radial = rexlib.from_dlpack(rng.uniform(size=n // 2 + 1))
	window = rexlib.em.GriddingWindow.kaiser_bessel(1.9, 15.0)

	numerator, _ = rexlib.em.insert_slices(
		rexlib.from_dlpack(numpy.zeros(shape, dtype=numpy.complex128)),
		rexlib.from_dlpack(numpy.zeros(shape)),
		rexlib.from_dlpack(images),
		transforms,
		radial,
		window,
		context=__setup_context
	)
	slices = rexlib.em.extract_slices(
		rexlib.from_dlpack(volume), transforms, radial, n, window,
		__setup_context
	)

	inserted = __full_spectrum_product(
		volume, numpy.asarray(numerator), volume_extent
	)
	extracted = __full_spectrum_product(numpy.asarray(slices), images, n)
	assert abs(inserted) > 1
	assert abs(inserted - extracted) < 1e-9 * abs(inserted)

def test_extract_slices_translates_as_translate_half_spectrum_2d(
	__setup_context
):
	n = 9
	rng = numpy.random.default_rng(5)
	volume = rexlib.from_dlpack(numpy.fft.rfftn(rng.normal(size=(18, 18, 18))))
	radial = rexlib.from_dlpack(numpy.ones(n // 2 + 1))
	window = rexlib.em.GriddingWindow.linear()
	centred = SKEWED.copy()
	centred[:, 3] = 0

	moved = rexlib.em.extract_slices(
		volume, rexlib.from_dlpack(SKEWED.copy()), radial, n, window,
		__setup_context
	)

	translated = rexlib.em.translate_half_spectrum_2d(
		rexlib.em.extract_slices(
			volume, rexlib.from_dlpack(centred), radial, n, window,
			__setup_context
		),
		rexlib.from_dlpack(SKEWED[:2, 3].copy()),
		__setup_context
	)
	assert numpy.allclose(numpy.asarray(moved), numpy.asarray(translated))

def test_extract_slices_writes_into_out(__setup_context):
	n = 8
	volume = numpy.fft.rfftn(numpy.random.default_rng(7).normal(size=(n, n, n)))
	memory = numpy.ones((n, n // 2 + 1), dtype=numpy.complex128)

	rexlib.em.extract_slices(
		rexlib.from_dlpack(volume),
		rexlib.from_dlpack(IDENTITY.copy()),
		rexlib.from_dlpack(numpy.ones(n // 2 + 1)),
		n,
		rexlib.em.GriddingWindow.nearest(),
		__setup_context,
		out=rexlib.from_dlpack(memory)
	)

	extracted = __extracted(n)
	assert numpy.allclose(memory[extracted], volume[0][extracted])
	assert numpy.all(memory[~extracted] == 0)

def test_extract_slices_uses_the_active_context():
	n = 4
	volume = numpy.ones((n, n, n // 2 + 1), dtype=numpy.complex128)

	with rexlib.device("cpu"):
		slices = rexlib.em.extract_slices(
			volume=rexlib.from_dlpack(volume),
			transforms=rexlib.from_dlpack(IDENTITY.copy()),
			radial_weights=rexlib.from_dlpack(numpy.ones(n // 2 + 1)),
			extent=n,
			window=rexlib.em.GriddingWindow.nearest()
		)

	assert numpy.asarray(slices)[0, 0] == 1

@pytest.mark.parametrize(
	"precision", ["exact", rexlib.em.WeightPrecision.exact]
)
def test_extract_slices_weighs_exactly_unless_told_otherwise(
	precision, __setup_context
):
	n = 8
	rng = numpy.random.default_rng(8)
	volume = rexlib.from_dlpack(numpy.fft.rfftn(rng.normal(size=(n, n, n))))
	transforms = rexlib.from_dlpack(SKEWED.copy())
	radial = rexlib.from_dlpack(numpy.ones(n // 2 + 1))
	window = rexlib.em.GriddingWindow.linear()

	default = rexlib.em.extract_slices(
		volume, transforms, radial, n, window, __setup_context
	)
	named = rexlib.em.extract_slices(
		volume, transforms, radial, n, window, __setup_context,
		weight_precision=precision
	)

	assert numpy.array_equal(numpy.asarray(default), numpy.asarray(named))

def test_extract_slices_coarse_stays_within_its_bound(__setup_context):
	n = 8
	rng = numpy.random.default_rng(9)
	spectrum = numpy.fft.rfftn(rng.normal(size=(2 * n,) * 3))
	volume = rexlib.from_dlpack(spectrum)
	transforms = rexlib.from_dlpack(SKEWED.copy())
	radial = rexlib.from_dlpack(numpy.ones(n // 2 + 1))
	window = rexlib.em.GriddingWindow.linear()

	exact = numpy.asarray(rexlib.em.extract_slices(
		volume, transforms, radial, n, window, __setup_context
	))
	coarse = numpy.asarray(rexlib.em.extract_slices(
		volume, transforms, radial, n, window, __setup_context,
		weight_precision="coarse"
	))

	# Each element reads 8 voxels, each weighed within 2 ** -7.
	bound = 8 * 2.0 ** -7 * numpy.abs(spectrum).max()
	assert numpy.all(numpy.abs(coarse - exact) <= bound)
	assert numpy.all(coarse[~__extracted(n)] == 0)

def test_extract_slices_rejects_an_unknown_weight_precision(__setup_context):
	n = 4
	volume = rexlib.from_dlpack(
		numpy.ones((n, n, n // 2 + 1), dtype=numpy.complex128)
	)
	transforms = rexlib.from_dlpack(IDENTITY.copy())
	radial_weights = rexlib.from_dlpack(numpy.ones(n // 2 + 1))
	with pytest.raises(KeyError):
		rexlib.em.extract_slices(
			volume,
			transforms,
			radial_weights,
			n,
			rexlib.em.GriddingWindow.linear(),
			__setup_context,
			weight_precision="fine"
		)

@pytest.mark.parametrize(
	("volume", "transforms", "radial_weights", "extent"),
	[
		(
			numpy.zeros((8, 6, 5), dtype=numpy.complex128),
			numpy.zeros((3, 4)),
			numpy.zeros(4),
			6,
		),
		(
			numpy.zeros((8, 8, 5), dtype=numpy.complex128),
			numpy.zeros((4, 4)),
			numpy.zeros(4),
			6,
		),
		(
			numpy.zeros((8, 8, 5), dtype=numpy.complex128),
			numpy.zeros((3, 4)),
			numpy.zeros(5),
			6,
		),
		(
			numpy.zeros((8, 8, 5), dtype=numpy.complex128),
			numpy.zeros((3, 4), dtype=numpy.float32),
			numpy.zeros(4),
			6,
		),
		(numpy.zeros((8, 8, 5)), numpy.zeros((3, 4)), numpy.zeros(4), 6),
		(
			numpy.zeros((8, 8, 5), dtype=numpy.complex128),
			numpy.zeros((3, 4)),
			numpy.zeros(4),
			0,
		),
	]
)
def test_extract_slices_rejects_mismatched_arguments(
	volume, transforms, radial_weights, extent, __setup_context
):
	with pytest.raises(ValueError):
		rexlib.em.extract_slices(
			rexlib.from_dlpack(volume),
			rexlib.from_dlpack(transforms),
			rexlib.from_dlpack(radial_weights),
			extent,
			rexlib.em.GriddingWindow.linear(),
			__setup_context
		)

def __extracted(n):
	"""Whether insert_slices inserts each frequency of a slice."""
	k_y = (numpy.fft.fftfreq(n) * n)[:, None]
	k_x = numpy.fft.rfftfreq(n) * n
	shell = numpy.floor(numpy.hypot(k_x, k_y) + 0.5)
	extracted = shell <= n // 2
	if n % 2 == 0:
		extracted &= (numpy.abs(k_y) != n // 2) & (k_x != n // 2)
	return extracted

def __full_spectrum_product(a, b, extent):
	"""Sum Re(conj(a) b) over the full spectra the half spectra stand for.

	An element counts twice, unless its x frequency is 0 or half an even
	`extent`, the extent of the signals along x.
	"""
	columns = numpy.arange(a.shape[-1])
	multiplicity = numpy.where((columns == 0) | (2 * columns == extent), 1, 2)
	return numpy.sum(multiplicity * (numpy.conj(a) * b).real)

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
