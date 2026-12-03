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
