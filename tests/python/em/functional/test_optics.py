# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

PIXEL_SIZE = 1.5

@pytest.mark.parametrize("n", [7, 8])
@pytest.mark.parametrize("dtype", [numpy.float32, numpy.float64])
def test_ctf_2d_matches_a_reference(n, dtype, __setup_context):
	parameters = numpy.array(
		[[18000, 12000, 0.6, 0], [9000, 15000, -1.2, 0.3]], dtype=dtype
	)

	result = rexlib.em.ctf_2d(
		rexlib.from_dlpack(parameters),
		n,
		__setup_optics(),
		PIXEL_SIZE,
		__setup_context
	)

	assert isinstance(result, rexlib.Array)
	values = numpy.asarray(result)
	assert values.dtype == dtype
	k_y, k_x = numpy.meshgrid(
		numpy.fft.fftfreq(n) * n, numpy.fft.rfftfreq(n) * n, indexing="ij"
	)
	expected = [
		__reference(n, *parameters[i].astype(float), k_x, k_y)
		for i in range(2)
	]
	tolerance = 1e-4 if dtype == numpy.float32 else 1e-9
	assert numpy.allclose(values, expected, rtol=0, atol=tolerance)

def test_ctf_1d_matches_a_reference(__setup_context):
	n = 9
	parameters = numpy.array([[18000, 0], [9000, 0.3], [-4000, 1.0]])

	result = numpy.asarray(rexlib.em.ctf_1d(
		rexlib.from_dlpack(parameters),
		n,
		__setup_optics(),
		PIXEL_SIZE,
		__setup_context
	))

	k = numpy.fft.rfftfreq(n) * n
	expected = [
		__reference(n, defocus, defocus, 0, phase_shift, k, 0 * k)
		for defocus, phase_shift in parameters
	]
	assert numpy.allclose(result, expected, rtol=0, atol=1e-9)

@pytest.mark.parametrize(
	("function", "count", "core"),
	[("ctf_1d", 2, (5,)), ("ctf_2d", 4, (8, 5))]
)
def test_ctf_keeps_the_batch_axes(function, count, core, __setup_context):
	result = getattr(rexlib.em, function)(
		rexlib.from_dlpack(numpy.zeros((2, 3, count))),
		8,
		__setup_optics(),
		PIXEL_SIZE,
		__setup_context
	)

	assert numpy.asarray(result).shape == (2, 3, *core)

@pytest.mark.parametrize(
	("function", "parameters", "shape"),
	[
		("ctf_1d", [18000, 0.1], (5,)),
		("ctf_2d", [18000, 12000, 0.6, 0.1], (8, 5))
	]
)
def test_ctf_writes_into_out(function, parameters, shape, __setup_context):
	memory = numpy.zeros(shape)
	ctf = getattr(rexlib.em, function)
	arguments = (
		rexlib.from_dlpack(numpy.array(parameters)),
		8,
		__setup_optics(),
		PIXEL_SIZE
	)

	expected = numpy.asarray(ctf(*arguments, __setup_context))
	ctf(*arguments, __setup_context, out=rexlib.from_dlpack(memory))

	assert numpy.array_equal(memory, expected)

def test_ctf_2d_takes_keyword_arguments(__setup_context):
	parameters = numpy.array([18000, 12000, 0.6, 0.1])

	named = rexlib.em.ctf_2d(
		parameters=rexlib.from_dlpack(parameters),
		extent=8,
		optics=__setup_optics(),
		pixel_size=PIXEL_SIZE,
		context=__setup_context
	)
	positional = rexlib.em.ctf_2d(
		rexlib.from_dlpack(parameters),
		8,
		__setup_optics(),
		PIXEL_SIZE,
		__setup_context
	)

	assert numpy.array_equal(numpy.asarray(named), numpy.asarray(positional))

@pytest.mark.parametrize(
	("function", "parameters", "shape"),
	[
		("ctf_1d", [18000, 0.1], (5,)),
		("ctf_2d", [18000, 12000, 0.6, 0.1], (8, 5))
	]
)
def test_ctf_uses_the_active_context(function, parameters, shape):
	with rexlib.device("cpu"):
		result = getattr(rexlib.em, function)(
			rexlib.from_dlpack(numpy.array(parameters)),
			8,
			__setup_optics(),
			PIXEL_SIZE
		)

	assert numpy.asarray(result).shape == shape

@pytest.mark.parametrize(
	("function", "count"), [("ctf_1d", 2), ("ctf_2d", 4)]
)
@pytest.mark.parametrize(
	("extent", "pixel_size"),
	[(0, 1.5), (8, 0.0), (8, -1.0), (8, float("inf")), (8, float("nan"))]
)
def test_ctf_rejects_what_the_operation_does(
	function, count, extent, pixel_size, __setup_context
):
	evaluate = getattr(rexlib.em, function)
	parameters = rexlib.from_dlpack(numpy.zeros(count))
	optics = __setup_optics()

	with pytest.raises(ValueError):
		evaluate(parameters, extent, optics, pixel_size, __setup_context)

def test_ctf_rejects_the_wrong_number_of_parameters(__setup_context):
	parameters = rexlib.from_dlpack(numpy.zeros((5, 2)))
	optics = __setup_optics()

	with pytest.raises(ValueError):
		rexlib.em.ctf_2d(parameters, 8, optics, PIXEL_SIZE, __setup_context)

def __setup_optics():
	return rexlib.em.CtfOptics(300, 2.7, 0.1)

def __reference(n, defocus_u, defocus_v, angle, phase_shift, k_x, k_y):
	optics = __setup_optics()
	wavelength = optics.wavelength
	s = numpy.hypot(k_x, k_y) / (n * PIXEL_SIZE)
	defocus = 0.5 * (defocus_u + defocus_v) + 0.5 * (
		defocus_u - defocus_v
	) * numpy.cos(2 * (numpy.arctan2(k_y, k_x) - angle))
	return numpy.sin(
		numpy.pi * wavelength * defocus * s**2
		- 0.5 * numpy.pi * 2.7e7 * wavelength**3 * s**4
		+ phase_shift
		+ numpy.arcsin(0.1)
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
