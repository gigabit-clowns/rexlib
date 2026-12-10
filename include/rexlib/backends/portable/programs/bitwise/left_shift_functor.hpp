// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief An element with its bits shifted leftwards.
 *
 * Computes for one element what the `left_shift` operation computes for each.
 */
struct left_shift_functor
{
	/**
	 * @brief Shift the bits of an integer leftwards.
	 *
	 * The shift is computed in the unsigned type of the promotion of the
	 * integer, where it is defined for a negative value too. It is
	 * undefined for a count that is negative or not less than the bits
	 * of that type.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param value The integer.
	 * @param count The number of places.
	 * @return T The integer with its bits moved towards the most
	 * significant one and zeros in their place, wrapped to its type.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T value, T count) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "left_shift_functor.inl"
