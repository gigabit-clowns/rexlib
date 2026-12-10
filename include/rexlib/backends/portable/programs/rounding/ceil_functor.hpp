// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The least integer not less than an element.
 *
 * Computes for one element what the `ceil` operation computes for each.
 */
struct ceil_functor
{
	/**
	 * @brief Round a floating point element upwards.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The least integer not less than it. An infinity or a NaN is
	 * returned as it is.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "ceil_functor.inl"
