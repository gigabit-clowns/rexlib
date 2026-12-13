# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib
from rexlib._binding.backends.cpu import hardware

@pytest.mark.parametrize('thread_count', [1, 3])
def test_creates_a_session_over_the_threads_it_is_given(thread_count):
	session = hardware.create_cpu_device_session(thread_count)
	assert isinstance(session, rexlib.hardware.DeviceSession)
	assert session.properties.type == rexlib.hardware.DeviceType.CPU

def test_creates_a_session_over_the_default_threads():
	session = hardware.create_cpu_device_session()
	assert isinstance(session, rexlib.hardware.DeviceSession)

def test_refuses_zero_threads():
	with pytest.raises(ValueError, match='at least one thread'):
		hardware.create_cpu_device_session(0)

def test_creates_a_new_session_on_each_call():
	first = hardware.create_cpu_device_session(1)
	second = hardware.create_cpu_device_session(1)
	assert first is not second

def test_runs_operations_over_its_threads():
	values = numpy.arange(1000, dtype=numpy.float32)
	with rexlib.device(hardware.create_cpu_device_session(3)):
		result = numpy.asarray(rexlib.add(
			rexlib.from_dlpack(values), rexlib.from_dlpack(values)
		))
	numpy.testing.assert_array_equal(result, 2 * values)
