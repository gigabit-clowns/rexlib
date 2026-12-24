# SPDX-License-Identifier: GPL-3.0-only

import copy

import numpy
import pytest

import rexlib

BINARY_OPERATORS = [
	('add', lambda x, y: x + y),
	('subtract', lambda x, y: x - y),
	('multiply', lambda x, y: x * y),
	('divide', lambda x, y: x / y),
	('modulo', lambda x, y: x % y),
]

IN_PLACE_OPERATORS = [
	('add', lambda x, y: x.__iadd__(y)),
	('subtract', lambda x, y: x.__isub__(y)),
	('multiply', lambda x, y: x.__imul__(y)),
	('divide', lambda x, y: x.__itruediv__(y)),
	('modulo', lambda x, y: x.__imod__(y)),
]

UNARY_OPERATORS = [
	('negate', lambda x: -x),
	('absolute', abs),
	('positive', lambda x: +x),
]

@pytest.mark.parametrize('name, operator', BINARY_OPERATORS)
def test_binary_operator_returns_an_array(name, operator, __setup_arrays):
	x, y = __setup_arrays
	with rexlib.device('cpu'):
		assert isinstance(operator(x, y), rexlib.Array)

@pytest.mark.parametrize('name, operator', UNARY_OPERATORS)
def test_unary_operator_returns_an_array(name, operator, __setup_arrays):
	x, _ = __setup_arrays
	with rexlib.device('cpu'):
		assert isinstance(operator(x), rexlib.Array)

@pytest.mark.parametrize('name, operator', IN_PLACE_OPERATORS)
def test_in_place_operator_keeps_the_same_array(name, operator, __setup_arrays):
	x, y = __setup_arrays
	with rexlib.device('cpu'):
		assert operator(x, y) is x

@pytest.mark.parametrize('name, operator', BINARY_OPERATORS)
def test_binary_operator_rejects_a_non_array(name, operator, __setup_arrays):
	x, _ = __setup_arrays
	with rexlib.device('cpu'), pytest.raises(TypeError):
		operator(x, 1)

@pytest.mark.parametrize('name, operator', BINARY_OPERATORS)
def test_binary_operator_needs_an_active_context(
	name, operator, __setup_arrays
):
	x, y = __setup_arrays
	with pytest.raises(RuntimeError):
		operator(x, y)

def test_copy_returns_a_new_array(__setup_arrays):
	x, _ = __setup_arrays
	with rexlib.device('cpu'):
		result = copy.copy(x)
	assert isinstance(result, rexlib.Array)
	assert result is not x

def test_deepcopy_returns_a_new_array(__setup_arrays):
	x, _ = __setup_arrays
	with rexlib.device('cpu'):
		result = copy.deepcopy(x)
	assert isinstance(result, rexlib.Array)
	assert result is not x

def test_operators_work_on_arrays_built_by_the_binding(__setup_arrays):
	x, y = __setup_arrays
	assert type(x) is rexlib.Array
	with rexlib.device('cpu'):
		assert isinstance(x + y, rexlib.Array)

def test_operators_scale_a_complex_array_by_a_real_one():
	z = numpy.array([2 + 4j, -6j], numpy.complex64)
	x = rexlib.from_dlpack(z.copy())
	scale = rexlib.from_dlpack(numpy.array([2, 4], numpy.float32))

	with rexlib.device('cpu'):
		assert numpy.array_equal(numpy.asarray(x * scale), [4 + 8j, -24j])
		assert numpy.array_equal(numpy.asarray(scale * x), [4 + 8j, -24j])
		assert numpy.array_equal(numpy.asarray(x / scale), [1 + 2j, -1.5j])

		x *= scale
		assert numpy.array_equal(numpy.asarray(x), [4 + 8j, -24j])
		x /= scale
		assert numpy.array_equal(numpy.asarray(x), z)

		with pytest.raises(ValueError):
			scale *= x

@pytest.fixture
def __setup_arrays():
	descriptor = rexlib.make_contiguous_array_descriptor(
		[2, 2], rexlib.NumericalType.float32
	)
	with rexlib.device('cpu'):
		x = rexlib.ones(descriptor)
		y = rexlib.ones(descriptor)
	return x, y
