# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

def __setup_values(shape, seed=0):
	return numpy.random.default_rng(seed).normal(size=shape)

def __setup_indices(shape, extent, seed=1):
	return numpy.random.default_rng(seed).integers(
		-extent, extent, size=shape, dtype=numpy.int64
	)

@pytest.mark.parametrize("axis", [0, 1, 2, -1])
def test_take_along_axis_matches_numpy(axis, __setup_context):
	x = __setup_values((3, 4, 5))
	shape = list(x.shape)
	shape[axis] = 7
	indices = __setup_indices(shape, x.shape[axis])

	result = rexlib.take_along_axis(
		rexlib.from_dlpack(x), rexlib.from_dlpack(indices), axis,
		context=__setup_context
	)

	assert numpy.array_equal(
		numpy.asarray(result), numpy.take_along_axis(x, indices, axis=axis)
	)

def test_take_along_axis_takes_the_nearest_end(__setup_context):
	x = __setup_values((4,))
	indices = numpy.array([4, 9, -5, -9], dtype=numpy.int64)

	result = rexlib.take_along_axis(
		rexlib.from_dlpack(x), rexlib.from_dlpack(indices), 0,
		context=__setup_context
	)

	assert numpy.array_equal(numpy.asarray(result), x[[3, 3, 0, 0]])

def test_take_along_axis_broadcasts_the_other_axes(__setup_context):
	x = __setup_values((3, 5))
	indices = numpy.array([4, 0], dtype=numpy.int64)

	result = rexlib.take_along_axis(
		rexlib.from_dlpack(x), rexlib.from_dlpack(indices), -1,
		context=__setup_context
	)

	assert numpy.array_equal(numpy.asarray(result), x[:, [4, 0]])

def test_take_along_axis_writes_into_an_output(__setup_context):
	x = __setup_values((3, 5))
	indices = __setup_indices((3, 2), 5)
	out = rexlib.from_dlpack(numpy.zeros((3, 2)))

	result = rexlib.take_along_axis(
		rexlib.from_dlpack(x), rexlib.from_dlpack(indices), 1,
		context=__setup_context, out=out
	)

	reference = numpy.take_along_axis(x, indices, axis=1)
	assert numpy.array_equal(numpy.asarray(out), reference)
	assert numpy.array_equal(numpy.asarray(result), reference)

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
