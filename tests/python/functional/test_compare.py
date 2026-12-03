# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

@pytest.mark.parametrize(
	("operation", "expected"),
	[
		(rexlib.equal, numpy.equal),
		(rexlib.not_equal, numpy.not_equal),
		(rexlib.less, numpy.less),
		(rexlib.less_equal, numpy.less_equal),
		(rexlib.greater, numpy.greater),
		(rexlib.greater_equal, numpy.greater_equal),
	]
)
def test_comparison_matches_numpy(operation, expected, __setup_context):
	x = numpy.array([[1.0, 2.0, 3.0], [4.0, 5.0, 6.0]])
	y = numpy.array([[3.0, 2.0, 1.0], [4.0, 0.0, 9.0]])

	result = operation(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.array_equal(numpy.asarray(result), expected(x, y))

def test_comparison_broadcasts(__setup_context):
	x = numpy.array([[1.0, 2.0, 3.0], [4.0, 5.0, 6.0]])
	y = numpy.array([2.0, 5.0, 3.0])

	result = rexlib.less(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.array_equal(numpy.asarray(result), x < y)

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
