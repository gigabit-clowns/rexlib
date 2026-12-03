# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

@pytest.mark.parametrize(
	("operation", "expected"),
	[
		(rexlib.floor, numpy.floor),
		(rexlib.ceil, numpy.ceil),
		(rexlib.trunc, numpy.trunc),
		(rexlib.round, numpy.round),
	]
)
def test_rounding_matches_numpy(operation, expected, __setup_context):
	x = numpy.array([[-2.7, -1.2, -0.4], [0.3, 1.6, 2.2]])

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
