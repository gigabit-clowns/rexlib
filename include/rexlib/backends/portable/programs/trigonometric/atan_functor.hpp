// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The inverse tangent of an element.
 *
 * Computes for one element what the `atan` operation computes for each.
 */
struct atan_functor
{
	/**
	 * @brief Take the inverse tangent of an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element, a floating point or a complex value.
	 * @return T The angle whose tangent it is, in radians: the principal value.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "atan_functor.inl"
