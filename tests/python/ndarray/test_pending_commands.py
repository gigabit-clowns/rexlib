# SPDX-License-Identifier: GPL-3.0-only

"""
What crosses to and from Python while a command that uses it has not run.

The arrays share the memory of a numpy array and are written on a device that
runs a command when it is first waited for, so that memory tells whether the
command has run.
"""

import gc
import os
import weakref

import numpy
import pytest

import rexlib

pytestmark = pytest.mark.dummy_plugins

def test_wait_runs_a_pending_write(__setup_contexts):
	deferred, _ = __setup_contexts
	source, array = __setup_doubled(deferred)
	assert source.tolist() == [1, 2, 3]

	rexlib.wait(array)

	assert source.tolist() == [2, 4, 6]

def test_the_buffer_protocol_runs_a_pending_write(__setup_contexts):
	deferred, _ = __setup_contexts
	source, array = __setup_doubled(deferred)

	view = memoryview(array)

	assert source.tolist() == [2, 4, 6]
	assert view.tolist() == [2, 4, 6]

def test_dlpack_runs_a_pending_write(__setup_contexts):
	deferred, _ = __setup_contexts
	source, array = __setup_doubled(deferred)

	capsule = array.__dlpack__()

	assert source.tolist() == [2, 4, 6]
	del capsule

def test_a_pending_command_keeps_alive_the_memory_it_takes(__setup_contexts):
	deferred, _ = __setup_contexts
	source = numpy.array([1, 2, 3], dtype=numpy.float32)
	alive = weakref.ref(source)
	array = rexlib.from_dlpack(source)
	result = rexlib.add(array, array, context=deferred)
	del source, array
	gc.collect()
	assert alive() is not None

	assert numpy.asarray(result).tolist() == [2, 4, 6]

	gc.collect()
	assert alive() is None

def test_the_cpu_runs_a_command_pending_on_another_device(__setup_contexts):
	deferred, cpu = __setup_contexts
	source = numpy.array([1, 2, 3], dtype=numpy.float32)
	array = rexlib.from_dlpack(source)
	doubled = rexlib.add(array, array, context=deferred)
	del source, array

	result = rexlib.add(doubled, doubled, context=cpu)

	assert numpy.asarray(result).tolist() == [4, 8, 12]

def test_a_view_numpy_keeps_does_not_wait_for_a_later_write(__setup_contexts):
	deferred, _ = __setup_contexts
	array = rexlib.from_dlpack(numpy.array([1, 2, 3], dtype=numpy.float32))
	view = numpy.asarray(array)

	rexlib.add(array, array, out=array, context=deferred)

	assert view.tolist() == [1, 2, 3]
	rexlib.wait(array)
	assert view.tolist() == [2, 4, 6]

def test_an_array_does_not_wait_for_a_later_write_of_its_source(
	__setup_contexts
):
	deferred, _ = __setup_contexts
	source = rexlib.from_dlpack(numpy.array([1, 2, 3], dtype=numpy.float32))
	array = rexlib.from_dlpack(source)

	rexlib.add(source, source, out=source, context=deferred)

	assert numpy.asarray(array).tolist() == [1, 2, 3]
	rexlib.wait(source)
	assert numpy.asarray(array).tolist() == [2, 4, 6]

def __setup_doubled(context):
	"""An array over numpy's memory that a pending command doubles."""
	source = numpy.array([1, 2, 3], dtype=numpy.float32)
	array = rexlib.from_dlpack(source)
	rexlib.add(array, array, out=array, context=context)
	return source, array

def __setup_context(catalog, backend):
	devices = rexlib.hardware.get_device_service(catalog)
	session = devices.create_device_session(
		rexlib.hardware.DeviceIndex(backend, 0)
	)
	return rexlib.dispatch.ExecutionContext(
		rexlib.hardware.DeviceContext(session),
		rexlib.dispatch.make_eager_dispatcher(
			rexlib.dispatch.get_program_service(catalog)
		),
	)

@pytest.fixture
def __setup_contexts():
	"""The device that runs commands later, and the CPU."""
	manager = rexlib.PluginManager()
	manager.load_plugin(os.environ['REXLIB_PYTHON_TEST_DEFERRED_PLUGIN'])
	catalog = rexlib.ServiceCatalog()
	catalog.register_plugins(manager)
	return (
		__setup_context(catalog, 'deferred'),
		__setup_context(catalog, 'cpu'),
	)
