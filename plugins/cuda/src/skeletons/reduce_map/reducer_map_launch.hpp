// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "reducer_map_launchers.hpp"

#include "../elementwise/functor_elementwise_launch.hpp"
#include "../reduction/reducer_reduction_launch.hpp"

#include <rexlib/core/meta/type_list.hpp>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The statistics a reducer finalizes the elements of a block of an
 * input of a given storage type into.
 *
 * A reducer of statistics computes its accumulator from the type of the
 * input alone, so it is handed that type as the output's too.
 *
 * @tparam Reducer The reducer.
 * @tparam In The storage type of the first input.
 */
template <typename Reducer, typename In>
using reduced_statistics_t = typename std::decay<
	decltype(
		std::declval<const Reducer&>().finalize(
			std::declval<const reduction_accumulator_t<Reducer, In, In>&>(),
			std::size_t()
		)
	)
>::type;

/**
 * @brief Get the launchers of a reduce-map with a portable reducer and a
 * portable functor over operands of given element types.
 *
 * @tparam Reducer The reducer of the statistics.
 * @tparam MapFunctor The functor of the map.
 * @tparam Outs The element type of each output.
 * @tparam Ins The element type of each input.
 * @return reduce_map_launcher The launchers over their storage types, with
 * the size and the alignment of the statistics.
 */
template <
	typename Reducer,
	typename MapFunctor,
	typename... Outs,
	typename... Ins
>
constexpr reduce_map_launcher<sizeof...(Outs), sizeof...(Ins)>
get_reducer_map_launcher(
	type_list<Outs...> output_element_types,
	type_list<Ins...> input_element_types
) noexcept;

/**
 * @brief Make the launchers of a reduce-map for an element type of the
 * pivot that a type rule admits.
 *
 * @tparam Rule The type rule. It has one pivot.
 * @tparam Reducer The reducer of the statistics.
 * @tparam MapFunctor The functor of the map.
 * @tparam Pivot The element type of the pivot.
 * @return reduce_map_launcher The launchers over the operand types the rule
 * gives for @p Pivot.
 */
template <
	typename Rule,
	typename Reducer,
	typename MapFunctor,
	typename Pivot
>
constexpr reduce_map_launcher<Rule::output_count, Rule::input_count>
make_reducer_map_launcher(std::true_type admitted) noexcept;

/**
 * @brief Make no launchers, for an element type of the pivot that a type
 * rule does not admit.
 *
 * @return reduce_map_launcher Launchers without launch functions.
 */
template <
	typename Rule,
	typename Reducer,
	typename MapFunctor,
	typename Pivot
>
constexpr reduce_map_launcher<Rule::output_count, Rule::input_count>
make_reducer_map_launcher(std::false_type admitted) noexcept;

/**
 * @brief Make the launchers of a reduce-map for a type rule.
 *
 * @tparam Rule The type rule. It has one pivot.
 * @tparam Reducer The reducer of the statistics.
 * @tparam MapFunctor The functor of the map.
 * @tparam Types The index of every element type, in the order of
 * numerical_type.
 * @return reduce_map_launch_table Launchers for each element type the rule
 * admits for its pivot, none for the others.
 */
template <
	typename Rule,
	typename Reducer,
	typename MapFunctor,
	std::size_t... Types
>
constexpr reduce_map_launch_table<Rule::output_count, Rule::input_count>
make_reducer_map_launch_table(std::index_sequence<Types...> types) noexcept;

} // namespace cuda
} // namespace rexlib

#include "reducer_map_launch.inl"
