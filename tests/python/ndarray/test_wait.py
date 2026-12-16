# SPDX-License-Identifier: GPL-3.0-only

import pytest

import rexlib

def test_returns_nothing_for_an_array_no_command_uses(__setup_context):
	array = __setup_array(__setup_context)
	assert rexlib.wait(array) is None

def test_returns_after_a_command_that_wrote_the_array(__setup_context):
	array = __setup_array(__setup_context)
	rexlib.add(array, array, out=array, context=__setup_context)
	assert rexlib.wait(array) is None

def test_refuses_what_is_not_an_array(__setup_context):
	with pytest.raises(TypeError):
		rexlib.wait(3)

def test_is_exported_by_the_package():
	assert 'wait' in rexlib.__all__

def __setup_array(context):
	descriptor = rexlib.make_contiguous_array_descriptor(
		[4, 6], rexlib.NumericalType.float32
	)
	return rexlib.zeros(descriptor, context=context)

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
