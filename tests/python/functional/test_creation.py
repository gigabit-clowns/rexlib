# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

def test_empty_returns_array(__setup_context):
	result = rexlib.empty(__setup_descriptor(), context=__setup_context)
	assert isinstance(result, rexlib.Array)

def test_zeros_returns_array(__setup_context):
	result = rexlib.zeros(__setup_descriptor(), context=__setup_context)
	assert isinstance(result, rexlib.Array)

def test_ones_returns_array(__setup_context):
	result = rexlib.ones(__setup_descriptor(), context=__setup_context)
	assert isinstance(result, rexlib.Array)

def test_full_returns_array(__setup_context):
	result = rexlib.full(__setup_descriptor(), 3.5, context=__setup_context)
	assert isinstance(result, rexlib.Array)

def test_full_supports_float16(__setup_context):
	descriptor = rexlib.make_contiguous_array_descriptor(
		[2, 2], rexlib.NumericalType.float16
	)
	result = rexlib.full(descriptor, 1.5, context=__setup_context)
	assert isinstance(result, rexlib.Array)

def test_copy_returns_array(__setup_context):
	source = rexlib.zeros(__setup_descriptor(), context=__setup_context)
	result = rexlib.copy(source, __setup_context)
	assert isinstance(result, rexlib.Array)

def test_fill_does_not_raise(__setup_context):
	target = rexlib.empty(__setup_descriptor(), context=__setup_context)
	rexlib.fill(target, 7.0, __setup_context)

@pytest.mark.parametrize(
	("bounds", "data_type", "expected"),
	[
		((5,), rexlib.NumericalType.int32, numpy.arange(5)),
		((2, 7), rexlib.NumericalType.int64, numpy.arange(2, 7)),
		((10, 0, -3), rexlib.NumericalType.int16, numpy.arange(10, 0, -3)),
		(
			(0.0, 1.0, 0.25), rexlib.NumericalType.float64,
			numpy.arange(0.0, 1.0, 0.25)
		),
		((3, 3), rexlib.NumericalType.float32, numpy.arange(3, 3)),
	],
	ids=str
)
def test_arange_matches_numpy(bounds, data_type, expected, __setup_context):
	result = rexlib.arange(
		*bounds,
		data_type=data_type,
		affinity=rexlib.hardware.MemoryResourceAffinity.host,
		context=__setup_context
	)

	assert result.data_type == data_type
	assert numpy.array_equal(numpy.asarray(result), expected)

def test_arange_counts_from_zero_given_a_step_alone(__setup_context):
	result = rexlib.arange(
		7, step=3,
		data_type=rexlib.NumericalType.int32,
		affinity=rexlib.hardware.MemoryResourceAffinity.host,
		context=__setup_context
	)

	assert numpy.array_equal(numpy.asarray(result), [0, 3, 6])

def test_arange_refuses_a_zero_step(__setup_context):
	with pytest.raises(ValueError):
		rexlib.arange(
			0, 5, 0,
			data_type=rexlib.NumericalType.int32,
			affinity=rexlib.hardware.MemoryResourceAffinity.host,
			context=__setup_context
		)

def test_arange_refuses_a_bound_its_data_type_cannot_hold(__setup_context):
	with pytest.raises(TypeError, match="int32"):
		rexlib.arange(
			0.5, 5,
			data_type=rexlib.NumericalType.int32,
			affinity=rexlib.hardware.MemoryResourceAffinity.host,
			context=__setup_context
		)

@pytest.mark.parametrize("endpoint", [True, False])
def test_linspace_matches_numpy(endpoint, __setup_context):
	result = rexlib.linspace(
		-1.0, 2.0, 7, endpoint,
		data_type=rexlib.NumericalType.float64,
		affinity=rexlib.hardware.MemoryResourceAffinity.host,
		context=__setup_context
	)

	assert numpy.allclose(
		numpy.asarray(result),
		numpy.linspace(-1.0, 2.0, 7, endpoint=endpoint)
	)

def test_linspace_includes_the_stop_by_default(__setup_context):
	result = rexlib.linspace(
		0, 1, 5,
		data_type=rexlib.NumericalType.float32,
		affinity=rexlib.hardware.MemoryResourceAffinity.host,
		context=__setup_context
	)

	assert numpy.asarray(result)[-1] == 1.0

@pytest.mark.parametrize(
	("shape", "expected"),
	[((2, 3), (2, 3)), ([4], (4,)), (5, (5,)), ((), ())]
)
def test_zeros_takes_a_shape_and_a_data_type(
	shape, expected, __setup_context
):
	result = rexlib.zeros(
		shape, rexlib.NumericalType.int16, context=__setup_context
	)

	assert tuple(result.shape) == expected
	assert result.data_type == rexlib.NumericalType.int16
	numpy.testing.assert_array_equal(
		numpy.asarray(result), numpy.zeros(expected, dtype=numpy.int16)
	)

def test_full_takes_a_shape_a_fill_value_and_a_data_type(__setup_context):
	result = rexlib.full(
		(2, 3), 2.5, rexlib.NumericalType.float64, context=__setup_context
	)

	numpy.testing.assert_array_equal(
		numpy.asarray(result), numpy.full((2, 3), 2.5)
	)

@pytest.mark.parametrize("name", ["empty", "zeros", "ones"])
def test_a_shape_without_a_data_type_is_refused(name, __setup_context):
	with pytest.raises(TypeError, match="data_type is required"):
		getattr(rexlib, name)((2, 3), context=__setup_context)

def test_a_descriptor_with_a_data_type_is_refused(__setup_context):
	descriptor = __setup_descriptor()
	with pytest.raises(TypeError, match="carries its own"):
		rexlib.zeros(
			descriptor, rexlib.NumericalType.float32, context=__setup_context
		)

def test_an_affinity_in_place_of_the_data_type_is_refused(__setup_context):
	with pytest.raises(TypeError, match="must be a NumericalType"):
		rexlib.zeros(
			(2, 3),
			rexlib.hardware.MemoryResourceAffinity.host,
			context=__setup_context
		)

def test_creation_allocates_on_the_device_by_default():
	with rexlib.device("cpu"):
		result = rexlib.ones((2, 2), rexlib.NumericalType.float32)
		values = rexlib.arange(3, data_type=rexlib.NumericalType.int32)
		samples = rexlib.linspace(
			0, 1, 3, data_type=rexlib.NumericalType.float32
		)

	numpy.testing.assert_array_equal(numpy.asarray(result), numpy.ones((2, 2)))
	numpy.testing.assert_array_equal(numpy.asarray(values), [0, 1, 2])
	numpy.testing.assert_array_equal(numpy.asarray(samples), [0, 0.5, 1])

def __setup_descriptor():
	return rexlib.make_contiguous_array_descriptor(
		[2, 3], rexlib.NumericalType.float32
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
