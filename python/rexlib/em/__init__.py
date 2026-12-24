# SPDX-License-Identifier: GPL-3.0-only

"""Electron microscopy.

The operations of `rexlib::em`, here rather than in a submodule of
their own, as the operations of `rexlib` are at the top of `rexlib`.
Each takes its execution context from the active one unless given one.
The types their parameters are made of are here too.
"""

from __future__ import annotations

from .._binding.em.ops.parameters import (
	CtfOptics as CtfOptics,
	GriddingProfile as GriddingProfile,
	GriddingWindow as GriddingWindow,
	WeightPrecision as WeightPrecision,
)
from ._functional import (
	correct_gridding_3d as correct_gridding_3d,
	correlate_ctf_slices as correlate_ctf_slices,
	correlate_slices as correlate_slices,
	correlate_weighted_slices as correlate_weighted_slices,
	ctf_1d as ctf_1d,
	ctf_2d as ctf_2d,
	extract_slices as extract_slices,
	half_spectrum_radial_average_2d as half_spectrum_radial_average_2d,
	half_spectrum_radial_average_3d as half_spectrum_radial_average_3d,
	half_spectrum_radial_correlation_2d as half_spectrum_radial_correlation_2d,
	half_spectrum_radial_correlation_3d as half_spectrum_radial_correlation_3d,
	half_spectrum_radial_count_2d as half_spectrum_radial_count_2d,
	half_spectrum_radial_count_3d as half_spectrum_radial_count_3d,
	half_spectrum_radial_cross_power_2d as half_spectrum_radial_cross_power_2d,
	half_spectrum_radial_cross_power_3d as half_spectrum_radial_cross_power_3d,
	half_spectrum_radial_power_2d as half_spectrum_radial_power_2d,
	half_spectrum_radial_power_3d as half_spectrum_radial_power_3d,
	insert_ctf_slices as insert_ctf_slices,
	insert_slices as insert_slices,
	insert_weighted_slices as insert_weighted_slices,
	match_ctf_slices_likelihood as match_ctf_slices_likelihood,
	match_slices_likelihood as match_slices_likelihood,
	match_weighted_slices_likelihood as match_weighted_slices_likelihood,
	radial_half_spectrum_2d as radial_half_spectrum_2d,
	radial_half_spectrum_3d as radial_half_spectrum_3d,
	resize_half_spectrum_2d as resize_half_spectrum_2d,
	resize_half_spectrum_3d as resize_half_spectrum_3d,
	standardize_background as standardize_background,
	standardize_background_2d as standardize_background_2d,
	standardize_background_3d as standardize_background_3d,
	translate_half_spectrum_2d as translate_half_spectrum_2d,
)

__all__ = [
	"CtfOptics",
	"GriddingProfile",
	"GriddingWindow",
	"WeightPrecision",
	"correct_gridding_3d",
	"correlate_ctf_slices",
	"correlate_slices",
	"correlate_weighted_slices",
	"ctf_1d",
	"ctf_2d",
	"extract_slices",
	"half_spectrum_radial_average_2d",
	"half_spectrum_radial_average_3d",
	"half_spectrum_radial_correlation_2d",
	"half_spectrum_radial_correlation_3d",
	"half_spectrum_radial_count_2d",
	"half_spectrum_radial_count_3d",
	"half_spectrum_radial_cross_power_2d",
	"half_spectrum_radial_cross_power_3d",
	"half_spectrum_radial_power_2d",
	"half_spectrum_radial_power_3d",
	"insert_ctf_slices",
	"insert_slices",
	"insert_weighted_slices",
	"match_ctf_slices_likelihood",
	"match_slices_likelihood",
	"match_weighted_slices_likelihood",
	"radial_half_spectrum_2d",
	"radial_half_spectrum_3d",
	"resize_half_spectrum_2d",
	"resize_half_spectrum_3d",
	"standardize_background",
	"standardize_background_2d",
	"standardize_background_3d",
	"translate_half_spectrum_2d",
]
