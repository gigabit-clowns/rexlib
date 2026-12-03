# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

@pytest.mark.parametrize(
	("operation", "expected"),
	[
		(rexlib.logical_and, numpy.logical_and),
		(rexlib.logical_or, numpy.logical_or),
		(rexlib.logical_xor, numpy.logical_xor),
	]
)
def test_binary_operation_matches_numpy(
	operation, expected, __setup_context
):
	x = numpy.array([True, True, False, False])
	y = numpy.array([True, False, True, False])

	result = operation(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.array_equal(numpy.asarray(result), expected(x, y))

def test_logical_not_matches_numpy(__setup_context):
	x = numpy.array([True, False])

	result = rexlib.logical_not(rexlib.from_dlpack(x), context=__setup_context)

	assert numpy.array_equal(numpy.asarray(result), numpy.logical_not(x))

@pytest.mark.parametrize(
	("operation", "expected"),
	[
		(rexlib.is_nan, numpy.isnan),
		(rexlib.is_inf, numpy.isinf),
		(rexlib.is_finite, numpy.isfinite),
	]
)
def test_classification_matches_numpy(operation, expected, __setup_context):
	x = numpy.array([0.0, -1.5, numpy.nan, numpy.inf, -numpy.inf])

	result = operation(rexlib.from_dlpack(x), context=__setup_context)

	assert numpy.array_equal(numpy.asarray(result), expected(x))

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
