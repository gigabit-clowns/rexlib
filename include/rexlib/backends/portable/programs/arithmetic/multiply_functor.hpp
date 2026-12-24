// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"
#include "../../numerical/is_complex_value.hpp"

#include <type_traits>

namespace rexlib
{
namespace portable
{

/**
 * @brief The product of two elements.
 *
 * Computes for one element what the `multiply` operation computes for each.
 */
struct multiply_functor
{
	/**
	 * @brief Multiply two elements.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The first factor.
	 * @param y The second factor.
	 * @return T The product, as @ref product_of multiplies them.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x, T y) const noexcept;

	/**
	 * @brief Multiply a complex element by a real one.
	 *
	 * @tparam T The complex type.
	 * @param x The complex factor.
	 * @param y The real factor.
	 * @return T The product: each part of @p x times @p y.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<is_complex_value<T>::value, T>::type
	operator()(const T &x, const typename T::value_type &y) const noexcept;

	/**
	 * @brief Multiply a real element by a complex one.
	 *
	 * @tparam T The complex type.
	 * @param x The real factor.
	 * @param y The complex factor.
	 * @return T The product: each part of @p y times @p x.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<is_complex_value<T>::value, T>::type
	operator()(const typename T::value_type &x, const T &y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "multiply_functor.inl"
