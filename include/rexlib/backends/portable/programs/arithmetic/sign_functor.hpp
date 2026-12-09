// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The sign of an element.
 *
 * Computes for one element what the `sign` operation computes for each.
 */
struct sign_functor
{
	/**
	 * @brief Get the sign of an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The sign, as @ref sign_of computes it.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "sign_functor.inl"
