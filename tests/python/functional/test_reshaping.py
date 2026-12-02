# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

def __make(shape):
	return numpy.arange(numpy.prod(shape), dtype=numpy.float32).reshape(shape)

def test_transpose_matches_numpy():
	x = __make((2, 3, 4))
	result = rexlib.transpose(rexlib.from_dlpack(x))
	assert numpy.array_equal(numpy.asarray(result), x.transpose())

def test_permute_axes_matches_numpy():
	x = __make((2, 3, 4))
	result = rexlib.permute_axes(rexlib.from_dlpack(x), (1, 2, 0))
	assert numpy.array_equal(
		numpy.asarray(result), numpy.transpose(x, (1, 2, 0))
	)

def test_swap_axes_matches_numpy():
	x = __make((2, 3, 4))
	result = rexlib.swap_axes(rexlib.from_dlpack(x), 0, -1)
	assert numpy.array_equal(numpy.asarray(result), numpy.swapaxes(x, 0, -1))

def test_matrix_transpose_matches_numpy():
	x = __make((2, 3, 4))
	result = rexlib.matrix_transpose(rexlib.from_dlpack(x))
	assert numpy.array_equal(numpy.asarray(result), numpy.matrix_transpose(x))

def test_move_axis_matches_numpy():
	x = __make((2, 3, 4, 5))
	result = rexlib.move_axis(rexlib.from_dlpack(x), 0, 2)
	assert numpy.array_equal(numpy.asarray(result), numpy.moveaxis(x, 0, 2))

def test_matrix_diagonal_matches_numpy():
	x = __make((2, 3, 4))
	result = rexlib.matrix_diagonal(rexlib.from_dlpack(x))
	assert numpy.array_equal(
		numpy.asarray(result), numpy.diagonal(x, axis1=-2, axis2=-1)
	)

def test_squeeze_matches_numpy():
	x = __make((1, 3, 1, 4))
	array = rexlib.from_dlpack(x)
	assert numpy.asarray(rexlib.squeeze(array)).shape == (3, 4)
	assert numpy.asarray(rexlib.squeeze(array, [-2])).shape == (1, 3, 4)

def test_squeeze_rejects_an_axis_whose_extent_is_not_one():
	array = rexlib.from_dlpack(__make((1, 3)))
	with pytest.raises(ValueError):
		rexlib.squeeze(array, [1])

def test_expand_dims_matches_numpy():
	x = __make((3, 4))
	result = rexlib.expand_dims(rexlib.from_dlpack(x), -2)
	assert numpy.array_equal(
		numpy.asarray(result), numpy.expand_dims(x, -2)
	)

def test_broadcast_to_matches_numpy():
	x = __make((3, 1))
	result = rexlib.broadcast_to(rexlib.from_dlpack(x), [2, 3, 4])
	assert numpy.array_equal(
		numpy.asarray(result), numpy.broadcast_to(x, (2, 3, 4))
	)

def test_a_view_aliases_its_input():
	x = __make((2, 3))
	result = rexlib.transpose(rexlib.from_dlpack(x))
	x[1, 2] = -1.0
	assert numpy.asarray(result)[2, 1] == -1.0

def test_reshape_of_a_contiguous_array_aliases_it(__setup_context):
	x = __make((2, 3, 4))
	result = rexlib.reshape(
		rexlib.from_dlpack(x), [6, 4], context=__setup_context
	)
	x[0, 0, 0] = -1.0
	assert numpy.array_equal(numpy.asarray(result), x.reshape(6, 4))

def test_reshape_of_a_transposed_array_copies_it(__setup_context):
	x = __make((2, 3, 4))
	transposed = rexlib.transpose(rexlib.from_dlpack(x))
	result = rexlib.reshape(transposed, [4, 6], context=__setup_context)
	expected = x.transpose().reshape(4, 6)
	x[0, 0, 0] = -1.0
	assert numpy.array_equal(numpy.asarray(result), expected)

def test_reshape_copy_does_not_alias(__setup_context):
	x = __make((2, 3))
	result = rexlib.reshape_copy(
		rexlib.from_dlpack(x), [3, 2], context=__setup_context
	)
	expected = x.reshape(3, 2).copy()
	x[0, 0] = -1.0
	assert numpy.array_equal(numpy.asarray(result), expected)

def test_reshape_rejects_another_element_count(__setup_context):
	array = rexlib.from_dlpack(__make((2, 3)))
	with pytest.raises(ValueError):
		rexlib.reshape(array, [4, 2], context=__setup_context)

def test_flatten_matches_numpy(__setup_context):
	x = __make((2, 3, 4))
	array = rexlib.from_dlpack(x)
	flat = rexlib.flatten(rexlib.swap_axes(array, 0, 1), __setup_context)
	assert numpy.array_equal(
		numpy.asarray(flat), numpy.swapaxes(x, 0, 1).flatten()
	)
	flat_copy = rexlib.flatten_copy(array, __setup_context)
	assert numpy.array_equal(numpy.asarray(flat_copy), x.flatten())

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
