# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

def test_sign_bit_matches_numpy(__setup_context):
	x = numpy.array([-2.0, -0.0, 0.0, 3.0, -numpy.inf])

	result = rexlib.sign_bit(rexlib.from_dlpack(x), context=__setup_context)

	assert numpy.array_equal(numpy.asarray(result), numpy.signbit(x))

def test_copysign_matches_numpy(__setup_context):
	x = numpy.array([1.0, -2.0, 3.0, -4.0])
	y = numpy.array([-1.0, 1.0, -0.0, 0.0])

	result = rexlib.copysign(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y),
		context=__setup_context
	)

	assert numpy.array_equal(numpy.asarray(result), numpy.copysign(x, y))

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
