// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The opposite of an element.
 *
 * Computes for one element what the `negate` operation computes for each.
 */
struct negate_functor
{
	/**
	 * @brief Negate an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The element with its sign changed, wrapped to its type.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "negate_functor.inl"
