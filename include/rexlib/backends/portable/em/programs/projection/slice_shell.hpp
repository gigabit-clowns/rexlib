// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../annotations.hpp"

#include <cstdint>

namespace rexlib
{
namespace portable
{

/**
 * @brief Get the shell of a frequency of a slice, if the slice holds it.
 *
 * The shell of k = (k_x, k_y) is |k| rounded to the nearest integer, with
 * halves up. A slice of extent n holds the frequencies whose shell is at
 * most n / 2, rounded down, less those whose x or y frequency is n / 2 or
 * -n / 2 for an even n. The weight of a shell decides the rest: a slice
 * extracts or inserts a frequency it holds when the radial weight of its
 * shell is not 0.
 *
 * @param extent The number of pixels n along each axis of the slice.
 * Positive.
 * @param k_x The frequency along x, in [-n / 2, n / 2].
 * @param k_y The frequency along y, in [-n / 2, n / 2].
 * @return std::int32_t The shell of k, or -1 when the slice does not hold
 * it.
 *
 * @see em::extract_slices_operation
 */
REXLIB_PORTABLE_FUNCTION
std::int32_t get_slice_shell(
	std::int32_t extent,
	std::int32_t k_x,
	std::int32_t k_y
) noexcept;

} // namespace portable
} // namespace rexlib

#include "slice_shell.inl"
