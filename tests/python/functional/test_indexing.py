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

def __add_at(x, indices, values, axis):
	# numpy.add.at adds one element after another, in the order of the
	# indices.
	result = x.copy()
	index = list(numpy.indices(indices.shape))
	index[axis] = indices
	numpy.add.at(result, tuple(index), values)
	return result

@pytest.mark.parametrize("axis", [0, 1, 2, -1])
@pytest.mark.parametrize("extent", [0, 2, 7])
def test_add_along_axis_matches_numpy(axis, extent, __setup_context):
	x = __setup_values((3, 4, 5))
	shape = list(x.shape)
	shape[axis] = extent
	indices = __setup_indices(shape, x.shape[axis])
	values = __setup_values(shape, seed=2)

	result = rexlib.add_along_axis(
		rexlib.from_dlpack(x), rexlib.from_dlpack(indices),
		rexlib.from_dlpack(values), axis, context=__setup_context
	)

	assert numpy.array_equal(
		numpy.asarray(result), __add_at(x, indices, values, axis)
	)

@pytest.mark.parametrize("dtype", [
	numpy.bool_, numpy.uint8, numpy.int16, numpy.int64, numpy.float16,
	numpy.float32, numpy.complex64, numpy.complex128
])
def test_add_along_axis_matches_numpy_for_every_kind_of_type(
	dtype, __setup_context
):
	x = (100 * __setup_values((3, 4))).astype(numpy.int64).astype(dtype)
	indices = __setup_indices((3, 9), 4)
	values = (100 * __setup_values((3, 9), seed=2)).astype(
		numpy.int64
	).astype(dtype)

	result = rexlib.add_along_axis(
		rexlib.from_dlpack(x), rexlib.from_dlpack(indices),
		rexlib.from_dlpack(values), 1, context=__setup_context
	)

	assert numpy.asarray(result).dtype == dtype
	assert numpy.array_equal(
		numpy.asarray(result), __add_at(x, indices, values, 1)
	)

def test_add_along_axis_takes_the_nearest_end(__setup_context):
	result = rexlib.add_along_axis(
		rexlib.from_dlpack(numpy.zeros(4)),
		rexlib.from_dlpack(numpy.array([4, 9, -5, -9], dtype=numpy.int64)),
		rexlib.from_dlpack(numpy.array([1.0, 2.0, 4.0, 8.0])),
		0, context=__setup_context
	)

	assert numpy.array_equal(numpy.asarray(result), [12.0, 0.0, 0.0, 3.0])

def test_add_along_axis_broadcasts_the_other_axes(__setup_context):
	x = __setup_values((3, 5))
	indices = numpy.array([[4], [0], [4]], dtype=numpy.int64)
	values = __setup_values((2, 3, 5), seed=2)

	result = rexlib.add_along_axis(
		rexlib.from_dlpack(x), rexlib.from_dlpack(indices),
		rexlib.from_dlpack(values), -2, context=__setup_context
	)

	reference = numpy.stack([x, x])
	reference[:, 2] += values[:, 0]
	reference[:, 0] += values[:, 1]
	reference[:, 2] += values[:, 2]
	assert numpy.array_equal(numpy.asarray(result), reference)

def test_add_along_axis_updates_an_array_in_place(__setup_context):
	x = __setup_values((3, 5))
	indices = __setup_indices((3, 8), 5)
	values = __setup_values((3, 8), seed=2)
	reference = __add_at(x, indices, values, 1)
	array = rexlib.from_dlpack(x)

	result = rexlib.add_along_axis(
		array, rexlib.from_dlpack(indices), rexlib.from_dlpack(values), 1,
		context=__setup_context, out=array
	)

	assert numpy.array_equal(numpy.asarray(array), reference)
	assert numpy.array_equal(numpy.asarray(result), reference)
	assert numpy.array_equal(x, reference)

@pytest.mark.parametrize("axis", [0, 1])
def test_add_along_axis_does_not_depend_on_the_threads(axis):
	# Magnitudes far apart, so that single precision sums depend on their
	# order, and enough elements for several threads.
	x = numpy.zeros((300, 300), dtype=numpy.float32)
	shape = [300, 300]
	shape[axis] = 2000
	exponents = __setup_indices(shape, 6, seed=3)
	values = (
		__setup_values(shape, seed=2) * 10.0 ** exponents
	).astype(numpy.float32)
	indices = __setup_indices(shape, 7)
	reference = __add_at(x, indices, values, axis)
	backwards = __add_at(
		x, numpy.flip(indices, axis), numpy.flip(values, axis), axis
	)
	assert not numpy.array_equal(reference, backwards)

	for threads in (1, 2, 3, 8):
		session = rexlib.cpu.create_cpu_device_session(threads)
		with rexlib.device(session):
			result = rexlib.add_along_axis(
				rexlib.from_dlpack(x), rexlib.from_dlpack(indices),
				rexlib.from_dlpack(values), axis
			)
			assert numpy.array_equal(numpy.asarray(result), reference)

def test_add_along_axis_rejects_values_of_another_extent(__setup_context):
	with pytest.raises(ValueError):
		rexlib.add_along_axis(
			rexlib.from_dlpack(numpy.zeros(4)),
			rexlib.from_dlpack(numpy.zeros(3, dtype=numpy.int64)),
			rexlib.from_dlpack(numpy.zeros(1)),
			0, context=__setup_context
		)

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
