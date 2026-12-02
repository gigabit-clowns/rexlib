# SPDX-License-Identifier: GPL-3.0-only

import pytest

from rexlib._binding.layout import Slice

def test_slice_exposes_its_start_count_and_step():
	s = Slice(-1, 3, -2)

	assert (s.start, s.count, s.step) == (-1, 3, -2)

def test_slice_properties_can_be_set():
	s = Slice(0, 1, 1)

	s.start = 2
	s.count = 4
	s.step = 3

	assert s == Slice(2, 4, 3)

def test_slices_compare_by_value():
	assert Slice(1, 2, 3) == Slice(1, 2, 3)
	assert Slice(1, 2, 3) != Slice(1, 2, 4)

def test_slice_is_unhashable():
	with pytest.raises(TypeError):
		hash(Slice(0, 1, 1))

def test_slice_refuses_a_negative_count():
	with pytest.raises(TypeError):
		Slice(0, -1, 1)

def test_slice_repr_names_its_fields():
	assert repr(Slice(1, 2, 3)) == "Slice(start=1, count=2, step=3)"
