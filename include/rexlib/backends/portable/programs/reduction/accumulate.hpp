// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

#include <type_traits>
#include <utility>

namespace rexlib
{
namespace portable
{

namespace detail
{

template <typename Reducer, typename A, typename... Values>
auto check_accumulate(int) -> decltype(
	std::declval<const Reducer&>().accumulate(
		std::declval<A>(),
		std::declval<Values>()...
	),
	std::true_type()
);

template <typename Reducer, typename A, typename... Values>
std::false_type check_accumulate(...);

} // namespace detail

/**
 * @brief Whether a reducer folds one element into an accumulator itself.
 *
 * @tparam Reducer The reducer.
 * @tparam A The accumulator type.
 * @tparam Values The types the element's values are computed in.
 */
template <typename Reducer, typename A, typename... Values>
struct has_accumulate
	: decltype(detail::check_accumulate<Reducer, A, Values...>(0))
{};

/**
 * @brief Fold one element into an accumulator.
 *
 * A reducer may fold an element into an accumulator in a way of its own,
 * cheaper than lifting it and merging, as `logsumexp`'s takes the
 * exponential of an element in the type it is computed in, where a merge
 * takes it in double. Its `accumulate` is called then; otherwise the
 * element is lifted and merged.
 *
 * @tparam A The accumulator type.
 * @tparam Reducer The reducer.
 * @tparam Values The types the element's values are computed in.
 * @param reducer The reducer.
 * @param accumulator The accumulator of the elements before.
 * @param values The values of the element.
 * @return A The accumulator of those elements and this one.
 */
template <typename A, typename Reducer, typename... Values>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<has_accumulate<Reducer, A, Values...>::value, A>::type
accumulate(
	const Reducer &reducer,
	const A &accumulator,
	const Values &...values
) noexcept;

/// @copydoc accumulate
template <typename A, typename Reducer, typename... Values>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<!has_accumulate<Reducer, A, Values...>::value, A>::type
accumulate(
	const Reducer &reducer,
	const A &accumulator,
	const Values &...values
) noexcept;

} // namespace portable
} // namespace rexlib

#include "accumulate.inl"
