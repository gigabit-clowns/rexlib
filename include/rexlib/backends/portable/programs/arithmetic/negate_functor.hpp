// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

#include <type_traits>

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
	 * @brief Negate an integer.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The element subtracted from zero, as @ref difference_of
	 * subtracts them: the lowest signed integer is its own opposite.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<std::is_integral<T>::value, T>::type
	operator()(T x) const noexcept;

	/**
	 * @brief Negate an element that is not an integer.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The element with its sign changed.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<!std::is_integral<T>::value, T>::type
	operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "negate_functor.inl"
