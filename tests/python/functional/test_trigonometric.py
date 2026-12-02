# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

@pytest.mark.parametrize(
	("operation", "expected"),
	[
		(rexlib.sin, numpy.sin),
		(rexlib.cos, numpy.cos),
		(rexlib.tan, numpy.tan),
		(rexlib.asin, numpy.arcsin),
		(rexlib.acos, numpy.arccos),
		(rexlib.atan, numpy.arctan),
		(rexlib.sinh, numpy.sinh),
		(rexlib.cosh, numpy.cosh),
		(rexlib.tanh, numpy.tanh),
		(rexlib.asinh, numpy.arcsinh),
		(rexlib.atanh, numpy.arctanh),
		(rexlib.degrees, numpy.degrees),
		(rexlib.radians, numpy.radians),
	]
)
def test_unary_operation_matches_numpy(operation, expected, __setup_context):
	x = numpy.array([[-0.9, -0.5, 0.0], [0.25, 0.5, 0.75]])

	result = operation(rexlib.from_dlpack(x), context=__setup_context)

	assert numpy.allclose(numpy.asarray(result), expected(x))

def test_acosh_matches_numpy(__setup_context):
	x = numpy.array([1.0, 1.5, 10.0])

	result = rexlib.acosh(rexlib.from_dlpack(x), context=__setup_context)

	assert numpy.allclose(numpy.asarray(result), numpy.arccosh(x))

def test_atan2_takes_y_first(__setup_context):
	y = numpy.array([1.0, 1.0, -1.0, 0.0])
	x = numpy.array([1.0, -1.0, -1.0, 2.0])

	result = rexlib.atan2(
		rexlib.from_dlpack(y), rexlib.from_dlpack(x),
		context=__setup_context
	)

	assert numpy.allclose(numpy.asarray(result), numpy.arctan2(y, x))

def test_hypot_matches_numpy(__setup_context):
	x = numpy.array([3.0, 5.0, 0.0])
	y = numpy.array([4.0, 12.0, 2.0])

	result = rexlib.hypot(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.allclose(numpy.asarray(result), numpy.hypot(x, y))

def test_sincos_returns_sine_and_cosine(__setup_context):
	x = numpy.linspace(-3.0, 3.0, 7)

	sine, cosine = rexlib.sincos(rexlib.from_dlpack(x), context=__setup_context)

	assert numpy.allclose(numpy.asarray(sine), numpy.sin(x))
	assert numpy.allclose(numpy.asarray(cosine), numpy.cos(x))

def test_sincos_writes_into_sine_and_cosine(__setup_context):
	x = numpy.array([0.0, 1.0])
	sine = rexlib.from_dlpack(numpy.zeros(2))
	cosine = rexlib.from_dlpack(numpy.zeros(2))

	rexlib.sincos(
		rexlib.from_dlpack(x), context=__setup_context,
		sine=sine, cosine=cosine
	)

	assert numpy.allclose(numpy.asarray(sine), numpy.sin(x))
	assert numpy.allclose(numpy.asarray(cosine), numpy.cos(x))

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
