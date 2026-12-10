// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief An element with the sign of another.
 *
 * Computes for one element what the `copysign` operation computes for each.
 */
struct copysign_functor
{
	/**
	 * @brief Compose a floating point element from two.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param magnitude The element whose magnitude is taken.
	 * @param sign The element whose sign is taken, which may be that
	 * of a zero or of a NaN.
	 * @return T The magnitude of the first with the sign of the second.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T magnitude, T sign) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "copysign_functor.inl"
