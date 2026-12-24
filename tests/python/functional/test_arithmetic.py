# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

@pytest.mark.parametrize(
	"operation",
	[
		rexlib.add,
		rexlib.subtract,
		rexlib.multiply,
		rexlib.divide,
		rexlib.modulo,
		rexlib.floor_divide,
	]
)
def test_binary_operation_returns_array(__setup_context, operation):
	x = __setup_array(__setup_context)
	y = __setup_array(__setup_context)
	result = operation(x, y, __setup_context)
	assert isinstance(result, rexlib.Array)

@pytest.mark.parametrize(
	"operation",
	[
		rexlib.negate,
		rexlib.abs,
		rexlib.sign,
	]
)
def test_unary_operation_returns_array(__setup_context, operation):
	x = __setup_array(__setup_context)
	result = operation(x, __setup_context)
	assert isinstance(result, rexlib.Array)

def test_operation_writes_into_out(__setup_context):
	x = __setup_array(__setup_context)
	y = __setup_array(__setup_context)
	out = __setup_array(__setup_context)
	result = rexlib.add(x, y, __setup_context, out=out)
	assert list(memoryview(out).cast("B").cast("f")) == [2.0] * 6
	assert list(memoryview(result).cast("B").cast("f")) == [2.0] * 6

@pytest.mark.parametrize(
	"operand",
	[None, [1.0, 2.0, 3.0], 1.0],
	ids=["none", "list", "scalar"],
)
def test_operation_refuses_an_operand_that_is_not_an_array(
	__setup_context, operand
):
	x = __setup_array(__setup_context)
	with pytest.raises(TypeError):
		rexlib.add(x, operand, __setup_context)
	with pytest.raises(TypeError):
		rexlib.negate(operand, __setup_context)

@pytest.mark.parametrize(
	("complex_type", "real_type"),
	[
		(numpy.complex64, numpy.float32),
		(numpy.complex128, numpy.float64),
	]
)
def test_a_complex_array_is_scaled_by_a_real_one(
	__setup_context, complex_type, real_type
):
	z = numpy.array([[1 + 2j, -3j, 4], [0.5, 1 - 1j, 7j]], complex_type)
	scale = numpy.array([2, -0.5, 4], real_type)
	x, y = rexlib.from_dlpack(z), rexlib.from_dlpack(scale)

	for result, expected in (
		(rexlib.multiply(x, y, __setup_context), z * scale),
		(rexlib.multiply(y, x, __setup_context), scale * z),
		(rexlib.divide(x, y, __setup_context), z / scale),
	):
		values = numpy.asarray(result)
		assert values.dtype == complex_type
		assert numpy.array_equal(values, expected)

def test_scaling_a_complex_array_writes_into_out(__setup_context):
	z = numpy.array([2 + 4j, -6j], numpy.complex64)
	x = rexlib.from_dlpack(z)
	scale = rexlib.from_dlpack(numpy.array([2, 4], numpy.float32))

	rexlib.divide(x, scale, __setup_context, out=x)

	assert numpy.array_equal(z, [1 + 2j, -1.5j])

def test_scaling_a_complex_array_refuses_other_types(__setup_context):
	z = rexlib.from_dlpack(numpy.ones(2, numpy.complex64))
	real = rexlib.from_dlpack(numpy.ones(2, numpy.float32))
	double = rexlib.from_dlpack(numpy.ones(2, numpy.float64))

	with pytest.raises(ValueError, match="complex_float32 or float32"):
		rexlib.multiply(z, double, __setup_context)
	with pytest.raises(ValueError, match="'result'"):
		rexlib.multiply(real, z, __setup_context, out=real)
	with pytest.raises(ValueError, match="'divisor'"):
		rexlib.divide(real, z, __setup_context)

def test_floor_divide_rounds_down(__setup_context):
	x = numpy.array([7.0, -7.0, 7.5, -0.5])
	y = numpy.array([2.0, 2.0, -2.0, 3.0])

	result = rexlib.floor_divide(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y), __setup_context
	)

	assert numpy.array_equal(numpy.asarray(result), numpy.floor_divide(x, y))

def test_sign_matches_numpy(__setup_context):
	x = numpy.array([-3.5, 0.0, 2.0], dtype=numpy.float32)

	result = rexlib.sign(rexlib.from_dlpack(x), __setup_context)

	assert numpy.array_equal(numpy.asarray(result), numpy.sign(x))

def test_divmod_matches_numpy(__setup_context):
	x = numpy.array([7, -7, 9, -1], dtype=numpy.int32)
	y = numpy.array([2, 2, -4, 3], dtype=numpy.int32)

	quotient, remainder = rexlib.divmod(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y), __setup_context
	)

	expected_quotient, expected_remainder = numpy.divmod(x, y)
	assert numpy.array_equal(numpy.asarray(quotient), expected_quotient)
	assert numpy.array_equal(numpy.asarray(remainder), expected_remainder)

def test_divmod_writes_into_quotient_and_remainder(__setup_context):
	x = numpy.array([7.0, -7.0])
	y = numpy.array([2.0, 2.0])
	quotient = rexlib.from_dlpack(numpy.zeros(2))
	remainder = rexlib.from_dlpack(numpy.zeros(2))

	rexlib.divmod(
		rexlib.from_dlpack(x), rexlib.from_dlpack(y), __setup_context,
		quotient=quotient, remainder=remainder
	)

	assert numpy.array_equal(numpy.asarray(quotient), [3.0, -4.0])
	assert numpy.array_equal(numpy.asarray(remainder), [1.0, 1.0])

def __setup_array(context):
	descriptor = rexlib.make_contiguous_array_descriptor(
		[2, 3], rexlib.NumericalType.float32
	)
	return rexlib.ones(descriptor, context=context)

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
