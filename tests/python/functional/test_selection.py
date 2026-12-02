# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

def test_where_matches_numpy(__setup_context):
	condition = numpy.array([[True, False, True], [False, False, True]])
	x = numpy.arange(6.0).reshape(2, 3)
	y = numpy.full((2, 3), -1.0)

	result = rexlib.where(
		rexlib.from_dlpack(condition),
		rexlib.from_dlpack(x),
		rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.array_equal(
		numpy.asarray(result), numpy.where(condition, x, y)
	)

def test_clip_matches_numpy(__setup_context):
	x = numpy.array([-3.0, -1.0, 0.5, 2.0, 7.0])
	lower = numpy.array([-2.0])
	upper = numpy.array([3.0])

	result = rexlib.clip(
		rexlib.from_dlpack(x),
		rexlib.from_dlpack(lower),
		rexlib.from_dlpack(upper),
		context=__setup_context
	)

	assert numpy.array_equal(
		numpy.asarray(result), numpy.clip(x, lower, upper)
	)

@pytest.mark.parametrize(
	("operation", "expected"),
	[
		(rexlib.maximum, numpy.maximum),
		(rexlib.minimum, numpy.minimum),
	]
)
def test_extremum_matches_numpy(operation, expected, __setup_context):
	x = numpy.array([1.0, 5.0, -3.0])
	y = numpy.array([2.0, 4.0, -3.0])

	result = operation(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.array_equal(numpy.asarray(result), expected(x, y))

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
