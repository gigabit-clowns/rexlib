// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The cube root of an element.
 *
 * Computes for one element what the `cbrt` operation computes for each.
 */
struct cbrt_functor
{
	/**
	 * @brief Take the cube root of a floating point element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T Its cube root, of the sign of the element.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "cbrt_functor.inl"
