// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <type_traits>
#include <utility>

namespace rexlib
{
namespace portable
{

/**
 * @brief Tell whether a type is the complex type of a backend.
 *
 * A type is complex when a value of it has a `real()` and an `imag()`
 * member, whichever library it comes from. A complex type also names the
 * type of its parts as `value_type`, and its functions, such as `abs` and
 * `conj`, are found by argument-dependent lookup.
 *
 * @tparam T The type a backend computes an element in.
 */
template <typename T, typename = void>
struct is_complex_value : std::false_type
{
};

template <typename T>
struct is_complex_value<
	T,
	decltype(
		static_cast<void>(std::declval<const T&>().real()),
		static_cast<void>(std::declval<const T&>().imag())
	)
> : std::true_type
{
};

} // namespace portable
} // namespace rexlib
