// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

#include <cstddef>

namespace rexlib
{
namespace portable
{

/**
 * @brief How far fftshift moves the elements of an axis.
 *
 * fftshift moves the zero frequency, at index 0, to the middle of the
 * axis, at index n/2: every element moves forward by n/2, cyclically.
 *
 * @see ops::fftshift_operation
 */
struct fftshift_shift_policy
{
	/**
	 * @brief Get the distance.
	 *
	 * @param extent The number n of elements of the axis.
	 * @return std::size_t n/2.
	 */
	REXLIB_PORTABLE_FUNCTION
	static std::size_t shift_amount(std::size_t extent) noexcept;
};

/**
 * @brief How far ifftshift moves the elements of an axis.
 *
 * ifftshift undoes fftshift: it moves every element back by n/2, which is
 * forward by n - n/2, cyclically. The two distances are the same on an axis
 * of even extent and differ by one on an axis of odd extent.
 *
 * @see ops::ifftshift_operation
 */
struct ifftshift_shift_policy
{
	/**
	 * @brief Get the distance.
	 *
	 * @param extent The number n of elements of the axis.
	 * @return std::size_t n - n/2, which is n itself when n is one: a move
	 * by a whole axis, which leaves it as it is.
	 */
	REXLIB_PORTABLE_FUNCTION
	static std::size_t shift_amount(std::size_t extent) noexcept;
};

} // namespace portable
} // namespace rexlib

#include "fftshift_shift.inl"
