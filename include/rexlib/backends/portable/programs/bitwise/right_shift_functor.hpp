// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief An element with its bits shifted rightwards.
 *
 * Computes for one element what the `right_shift` operation computes for each.
 */
struct right_shift_functor
{
	/**
	 * @brief Shift the bits of an integer rightwards.
	 *
	 * The shift is undefined for a count that is negative or not less
	 * than the bits of the promotion of the integer.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param value The integer.
	 * @param count The number of places.
	 * @return T The integer with its bits moved towards the least
	 * significant one. Copies of the sign bit take their place in a
	 * signed integer, and zeros in an unsigned one.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T value, T count) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "right_shift_functor.inl"
