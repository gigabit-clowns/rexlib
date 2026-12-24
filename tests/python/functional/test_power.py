# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

def test_power_matches_numpy(__setup_context):
	x = numpy.array([[1.0, 2.0, 3.0], [0.5, 4.0, 9.0]])
	y = numpy.array([[2.0, 3.0, 0.5], [-1.0, 0.0, 1.5]])

	result = rexlib.power(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.allclose(numpy.asarray(result), numpy.power(x, y))

@pytest.mark.parametrize(
	("operation", "expected"),
	[
		(rexlib.square, numpy.square),
		(rexlib.reciprocal, numpy.reciprocal),
		(rexlib.sqrt, numpy.sqrt),
		(rexlib.cbrt, numpy.cbrt),
		(rexlib.exp, numpy.exp),
		(rexlib.exp2, numpy.exp2),
		(rexlib.expm1, numpy.expm1),
		(rexlib.log, numpy.log),
		(rexlib.log2, numpy.log2),
		(rexlib.log10, numpy.log10),
		(rexlib.log1p, numpy.log1p),
	]
)
def test_unary_operation_matches_numpy(operation, expected, __setup_context):
	x = numpy.array([[0.25, 1.0, 2.0], [3.5, 8.0, 1e-9]])

	result = operation(rexlib.from_dlpack(x), context=__setup_context)

	assert numpy.allclose(numpy.asarray(result), expected(x))

@pytest.mark.parametrize(
	("data_type", "real_type"),
	[
		(numpy.complex64, numpy.float32),
		(numpy.complex128, numpy.float64),
		(numpy.float32, numpy.float32),
		(numpy.int16, numpy.int16),
	]
)
def test_abs2_matches_numpy(data_type, real_type, __setup_context):
	parts = numpy.array([[3.0, -1.0, 0.0], [7.0, -5.0, 2.0]])
	x = parts.astype(data_type)
	if numpy.iscomplexobj(x):
		x += 1j * numpy.array([[4.0, 2.0, -6.0], [0.0, 1.0, 9.0]])

	result = rexlib.abs2(rexlib.from_dlpack(x), context=__setup_context)

	assert numpy.asarray(result).dtype == real_type
	assert numpy.array_equal(
		numpy.asarray(result), x.real * x.real + x.imag * x.imag
	)

def __softmax(x, axis=None):
	shifted = numpy.exp(x - numpy.amax(x, axis=axis, keepdims=True))
	return shifted / numpy.sum(shifted, axis=axis, keepdims=True)

@pytest.mark.parametrize("axes", [None, [0], [-1], [0, 2]])
def test_softmax_matches_numpy(axes, __setup_context):
	x = numpy.array(
		[[[1.0, -2.0, 0.0], [4.0, 0.5, -1.0]],
		[[3.0, 0.0, 2.5], [-6.0, 1.0, 2.0]]]
	)

	result = rexlib.softmax(
		rexlib.from_dlpack(x), axes, context=__setup_context
	)

	axis = None if axes is None else tuple(axes)
	assert result.shape == x.shape
	assert numpy.allclose(numpy.asarray(result), __softmax(x, axis))

def test_softmax_does_not_overflow(__setup_context):
	x = numpy.array(
		[[100000.0, 100001.0, 99999.0], [-100000.0, -numpy.inf, -100001.0]],
		dtype=numpy.float32
	)

	result = rexlib.softmax(
		rexlib.from_dlpack(x), [1], context=__setup_context
	)

	reference = __softmax(x.astype(numpy.float64), 1)
	assert numpy.asarray(result).dtype == numpy.float32
	assert numpy.allclose(numpy.asarray(result), reference, rtol=1e-6)

def test_softmax_writes_over_its_input(__setup_context):
	x = numpy.array([[1.0, -2.0, 0.0], [4.0, 0.5, -1.0]])
	reference = __softmax(x, 1)
	scores = rexlib.from_dlpack(x)

	result = rexlib.softmax(scores, [1], context=__setup_context, out=scores)

	assert numpy.allclose(numpy.asarray(scores), reference)
	assert numpy.allclose(numpy.asarray(result), reference)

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
