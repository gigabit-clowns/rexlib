# SPDX-License-Identifier: GPL-3.0-only

import pytest

import rexlib

@pytest.mark.parametrize('threads', [None, 1, 3])
def test_creates_a_session_described_as_the_device_service_does(threads):
	catalog = rexlib.ServiceCatalog()
	devices = rexlib.hardware.get_device_service(catalog)
	expected = devices.get_device_properties(
		rexlib.hardware.DeviceIndex('cpu', 0)
	)

	session = rexlib.cpu.create_cpu_device_session(threads)

	assert session.properties.type == expected.type
	assert session.properties.name == expected.name
	assert (
		session.properties.total_memory_bytes == expected.total_memory_bytes
	)
	assert (
		session.properties.optimal_data_alignment
		== expected.optimal_data_alignment
	)

def test_refuses_zero_threads():
	with pytest.raises(ValueError):
		rexlib.cpu.create_cpu_device_session(0)

def test_is_not_the_session_device_activates():
	session = rexlib.cpu.create_cpu_device_session(2)
	with rexlib.device('cpu') as context:
		assert context.device_context.device_session is not session
	with rexlib.device(session) as context:
		assert context.device_context.device_session is session
