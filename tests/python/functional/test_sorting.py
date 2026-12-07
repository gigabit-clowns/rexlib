# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

def __setup_values(shape, seed=0):
	# Few distinct values, so that equal elements meet.
	return numpy.random.default_rng(seed).integers(
		-4, 5, size=shape
	).astype(numpy.float64)

def __select_largest(x, k, axis):
	order = numpy.argsort(-x, axis=axis, kind="stable")
	indices = numpy.take(order, numpy.arange(k), axis=axis)
	return numpy.take_along_axis(x, indices, axis=axis), indices

@pytest.mark.parametrize("axis", [0, 1, 2, -1])
@pytest.mark.parametrize("k", [0, 1, 3])
def test_top_k_matches_a_stable_sort(axis, k, __setup_context):
	x = __setup_values((3, 4, 5))

	values, indices = rexlib.top_k(
		rexlib.from_dlpack(x), k, axis, context=__setup_context
	)

	reference_values, reference_indices = __select_largest(x, k, axis)
	assert numpy.array_equal(numpy.asarray(values), reference_values)
	assert numpy.array_equal(numpy.asarray(indices), reference_indices)
	assert numpy.asarray(indices).dtype == numpy.int64

def test_top_k_selects_the_whole_axis(__setup_context):
	x = __setup_values((6, 7))

	values, indices = rexlib.top_k(
		rexlib.from_dlpack(x), 7, 1, context=__setup_context
	)

	reference_values, reference_indices = __select_largest(x, 7, 1)
	assert numpy.array_equal(numpy.asarray(values), reference_values)
	assert numpy.array_equal(numpy.asarray(indices), reference_indices)

def test_top_k_puts_not_a_number_first(__setup_context):
	x = numpy.array([1.0, numpy.nan, 3.0, numpy.nan, 2.0])

	values, indices = rexlib.top_k(
		rexlib.from_dlpack(x), 3, 0, context=__setup_context
	)

	assert numpy.array_equal(numpy.asarray(indices), [1, 3, 2])
	assert numpy.array_equal(
		numpy.asarray(values), [numpy.nan, numpy.nan, 3.0], equal_nan=True
	)

def test_top_k_keeps_the_type_of_the_array(__setup_context):
	x = numpy.array([[3, 250, 7], [9, 9, 1]], dtype=numpy.uint8)

	values, indices = rexlib.top_k(
		rexlib.from_dlpack(x), 2, -1, context=__setup_context
	)

	assert numpy.asarray(values).dtype == numpy.uint8
	assert numpy.array_equal(numpy.asarray(values), [[250, 7], [9, 9]])
	assert numpy.array_equal(numpy.asarray(indices), [[1, 2], [0, 1]])

def test_top_k_writes_into_the_outputs(__setup_context):
	x = __setup_values((4, 6))
	values_out = rexlib.from_dlpack(numpy.zeros((4, 2)))
	indices_out = rexlib.from_dlpack(numpy.zeros((4, 2), dtype=numpy.int64))

	values, indices = rexlib.top_k(
		rexlib.from_dlpack(x), 2, 1, context=__setup_context,
		values_out=values_out, indices_out=indices_out
	)

	reference_values, reference_indices = __select_largest(x, 2, 1)
	assert numpy.array_equal(numpy.asarray(values_out), reference_values)
	assert numpy.array_equal(numpy.asarray(indices_out), reference_indices)
	assert numpy.array_equal(numpy.asarray(values), reference_values)
	assert numpy.array_equal(numpy.asarray(indices), reference_indices)

def test_top_k_uses_the_active_context():
	x = __setup_values((4, 6))

	with rexlib.device('cpu'):
		values, indices = rexlib.top_k(rexlib.from_dlpack(x), 2, 0)

	reference_values, reference_indices = __select_largest(x, 2, 0)
	assert numpy.array_equal(numpy.asarray(values), reference_values)
	assert numpy.array_equal(numpy.asarray(indices), reference_indices)

def test_top_k_rejects_more_elements_than_the_axis_holds(__setup_context):
	x = __setup_values((4, 6))

	with pytest.raises(ValueError):
		rexlib.top_k(rexlib.from_dlpack(x), 7, 1, context=__setup_context)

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
