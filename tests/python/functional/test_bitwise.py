# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

@pytest.mark.parametrize(
	("operation", "expected"),
	[
		(rexlib.bitwise_and, numpy.bitwise_and),
		(rexlib.bitwise_or, numpy.bitwise_or),
		(rexlib.bitwise_xor, numpy.bitwise_xor),
		(rexlib.left_shift, numpy.left_shift),
		(rexlib.right_shift, numpy.right_shift),
	]
)
def test_binary_operation_matches_numpy(
	operation, expected, __setup_context
):
	x = numpy.array([[0, 1, 6], [12, 255, 1024]], dtype=numpy.int32)
	y = numpy.array([[3, 1, 2], [5, 4, 3]], dtype=numpy.int32)

	result = operation(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.array_equal(numpy.asarray(result), expected(x, y))

def test_bitwise_not_matches_numpy(__setup_context):
	x = numpy.array([0, 1, -7, 1024], dtype=numpy.int32)

	result = rexlib.bitwise_not(rexlib.from_dlpack(x), context=__setup_context)

	assert numpy.array_equal(numpy.asarray(result), numpy.invert(x))

def test_operation_writes_into_out(__setup_context):
	x = numpy.array([5, 6, 7], dtype=numpy.int32)
	y = numpy.array([3, 3, 3], dtype=numpy.int32)
	out = rexlib.from_dlpack(numpy.zeros(3, dtype=numpy.int32))

	result = rexlib.bitwise_and(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context, out=out
	)

	assert numpy.array_equal(numpy.asarray(out), x & y)
	assert numpy.array_equal(numpy.asarray(result), x & y)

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
