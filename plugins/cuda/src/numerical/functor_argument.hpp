// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Names the types a kernel computes in: included by `.cu` files only.

#include "element_types.hpp"

#include <rexlib/core/numerical/scalar_value.hpp>

#include <complex>
#include <type_traits>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Convert a scalar to a real type a kernel computes in.
 */
template <typename T>
T compute_value_cast(const scalar_value &value, std::false_type is_complex);

/**
 * @brief Convert a scalar to a complex type a kernel computes in, through
 * the host's complex of the same parts.
 */
template <typename T>
T compute_value_cast(const scalar_value &value, std::true_type is_complex);

/**
 * @brief Convert a scalar to a type a kernel computes in.
 *
 * Converts as `scalar_value_cast` does, so a parameter of an operation
 * takes the same value here as on the CPU.
 *
 * @tparam T The compute type of an element.
 * @param value The scalar.
 * @return T Its value.
 * @throws std::bad_cast If the type of the scalar does not convert to
 * @p T, as a complex one to a real one.
 */
template <typename T>
T compute_value_cast(const scalar_value &value);

/**
 * @brief Hand over an argument that is not a scalar as it is.
 */
template <typename T, typename Argument>
const Argument& make_functor_argument(
	const Argument &argument,
	std::false_type is_scalar
) noexcept;

/**
 * @brief Convert an argument that is a scalar to the type the functor
 * computes in.
 */
template <typename T, typename Argument>
T make_functor_argument(const Argument &argument, std::true_type is_scalar);

/**
 * @brief Make what a functor is constructed with from an argument of its
 * operation.
 *
 * @tparam T The type the functor computes in.
 * @tparam Argument The type of the argument.
 * @param argument The argument.
 * @return The value of @p argument in @p T if it is a `scalar_value`, which
 * holds a value of the element type, and @p argument itself otherwise.
 * @throws std::bad_cast If @p argument is a scalar that does not convert to
 * @p T.
 */
template <typename T, typename Argument>
decltype(auto) make_functor_argument(const Argument &argument);

} // namespace cuda
} // namespace rexlib

#include "functor_argument.inl"
