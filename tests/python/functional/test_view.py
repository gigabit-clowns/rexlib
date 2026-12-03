# SPDX-License-Identifier: GPL-3.0-only

import numpy
import pytest

import rexlib

def __setup_values():
	return numpy.arange(60.0).reshape(3, 4, 5)

@pytest.mark.parametrize(
	"subscripts",
	[
		1,
		-1,
		(1, 2),
		slice(1, 3),
		(slice(None), slice(None, None, 2)),
		(slice(None, None, -1), 0),
		(slice(-1, 0, -2), slice(1, -1)),
		(Ellipsis, 3),
		(0, Ellipsis, slice(1, 4)),
		(None, 1),
		(slice(None), None, 2, None),
		(slice(5, 9),),
		(slice(2, 1),),
		(),
	],
	ids=str
)
def test_subarray_matches_numpy_indexing(subscripts):
	x = __setup_values()

	result = rexlib.subarray(rexlib.from_dlpack(x), subscripts)

	assert result.shape == x[subscripts].shape
	assert numpy.array_equal(numpy.asarray(result), x[subscripts])

def test_subarray_aliases_its_input():
	x = __setup_values()

	view = rexlib.subarray(rexlib.from_dlpack(x), (1, slice(None, 2)))
	numpy.asarray(view)[...] = -1.0

	assert numpy.all(x[1, :2] == -1.0)
	assert numpy.all(x[1, 2:] >= 0.0)

def test_subarray_takes_a_slice_of_the_binding():
	x = __setup_values()
	every_other = rexlib._binding.layout.Slice(0, 2, 2)

	result = rexlib._binding.functional.subarray(
		rexlib.from_dlpack(x), [1, every_other]
	)

	assert numpy.array_equal(numpy.asarray(result), x[1, 0:4:2])

@pytest.mark.parametrize(
	"subscripts",
	[(0, 0, 0, 0), (0, 0, 0, slice(None))],
	ids=["indices", "slice"]
)
def test_subarray_refuses_more_subscripts_than_axes(subscripts):
	x = rexlib.from_dlpack(__setup_values())
	with pytest.raises(ValueError):
		rexlib.subarray(x, subscripts)

def test_subarray_refuses_two_ellipses():
	x = rexlib.from_dlpack(__setup_values())
	with pytest.raises(ValueError):
		rexlib.subarray(x, (Ellipsis, 0, Ellipsis))

def test_subarray_refuses_an_index_outside_its_axis():
	x = rexlib.from_dlpack(__setup_values())
	with pytest.raises(IndexError):
		rexlib.subarray(x, 3)

def test_subarray_refuses_a_subscript_of_another_type():
	x = rexlib.from_dlpack(__setup_values())
	with pytest.raises(TypeError):
		rexlib.subarray(x, 1.5)
