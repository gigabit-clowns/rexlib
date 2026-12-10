// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The disjunction of two elements.
 *
 * Computes for one element what the `logical_or` operation computes for each.
 */
struct logical_or_functor
{
	/**
	 * @brief Combine the truth values of two elements.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The first element.
	 * @param y The second element.
	 * @return bool Whether either is true, as @ref boolean_cast
	 * reads them.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	bool operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "logical_or_functor.inl"
