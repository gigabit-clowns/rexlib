// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The exclusive disjunction of two elements.
 *
 * Computes for one element what the `logical_xor` operation computes for each.
 */
struct logical_xor_functor
{
	/**
	 * @brief Combine the truth values of two elements.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The first element.
	 * @param y The second element.
	 * @return bool Whether exactly one is true, as @ref boolean_cast
	 * reads them.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	bool operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "logical_xor_functor.inl"
