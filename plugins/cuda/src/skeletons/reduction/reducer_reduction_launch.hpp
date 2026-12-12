// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "reducer_reduction_launchers.hpp"

#include "../../loops/reduction_launch.hpp"
#include "../../numerical/element_types.hpp"

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/type_rule/type_rule_operand_types.hpp>
#include <rexlib/core/operation/type_rule/type_rule_pivots_in_domain.hpp>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Launch a pass of a reduction with a portable reducer over operands
 * of given storage types.
 *
 * A @ref reduction_launch_signature.
 *
 * @tparam Reducer The reducer.
 * @tparam Counters Number of counters of the reduced layout.
 * @tparam Out The storage type of the output.
 * @tparam Ins The storage type of each input.
 */
template <
	typename Reducer,
	std::size_t Counters,
	typename Out,
	typename... Ins
>
void launch_reducer_reduction(
	cudaStream_t stream,
	unsigned grid_size,
	const reduction_pass &pass,
	const flat_layout<sizeof...(Ins) + 1> &kept,
	const flat_layout<sizeof...(Ins) + Counters> &reduced,
	void *output,
	const std::array<const void*, sizeof...(Ins)> &inputs,
	void *scratch
);

/**
 * @brief Get the launcher of a portable reducer over operands of given
 * storage types.
 *
 * @tparam Reducer The reducer.
 * @tparam Counters Number of counters of the reduced layout.
 * @tparam Out The storage type of the output, which need not be that of an
 * element type: the statistics of a reduce-map are an output of their own
 * type.
 * @tparam Ins The storage type of each input.
 * @return reduction_launcher The launcher, with the size and the alignment
 * of the accumulator.
 */
template <
	typename Reducer,
	std::size_t Counters,
	typename Out,
	typename... Ins
>
constexpr reduction_launcher<sizeof...(Ins), Counters>
get_storage_reducer_launcher() noexcept;

/**
 * @brief Get the launcher of a portable reducer over operands of given
 * element types.
 *
 * @tparam Reducer The reducer.
 * @tparam Counters Number of counters of the reduced layout.
 * @tparam Out The element type of the output.
 * @tparam Ins The element type of each input.
 * @return reduction_launcher The launcher over their storage types, with
 * the size and the alignment of the accumulator.
 */
template <
	typename Reducer,
	std::size_t Counters,
	typename Out,
	typename... Ins
>
constexpr reduction_launcher<sizeof...(Ins), Counters> get_reducer_launcher(
	type_list<Out> output_element_types,
	type_list<Ins...> input_element_types
) noexcept;

/**
 * @brief Make the launcher of a portable reducer for an element type of
 * the pivot that a type rule admits.
 *
 * @tparam Rule The type rule. It has one pivot and one output.
 * @tparam Reducer The reducer.
 * @tparam Counters Number of counters of the reduced layout.
 * @tparam Pivot The element type of the pivot.
 * @return reduction_launcher The launcher over the operand types the rule
 * gives for @p Pivot.
 */
template <
	typename Rule,
	typename Reducer,
	std::size_t Counters,
	typename Pivot
>
constexpr reduction_launcher<Rule::input_count, Counters>
make_reducer_launcher(std::true_type admitted) noexcept;

/**
 * @brief Make no launcher, for an element type of the pivot that a type
 * rule does not admit.
 *
 * @return reduction_launcher A launcher without a launch function.
 */
template <
	typename Rule,
	typename Reducer,
	std::size_t Counters,
	typename Pivot
>
constexpr reduction_launcher<Rule::input_count, Counters>
make_reducer_launcher(std::false_type admitted) noexcept;

/**
 * @brief Make the launchers of a portable reducer for a type rule.
 *
 * @tparam Rule The type rule. It has one pivot and one output.
 * @tparam Reducer The reducer.
 * @tparam Counters Number of counters of the reduced layout.
 * @tparam Types The index of every element type, in the order of
 * numerical_type.
 * @return reduction_launch_table One launcher for each element type the
 * rule admits for its pivot, none for the others.
 */
template <
	typename Rule,
	typename Reducer,
	std::size_t Counters,
	std::size_t... Types
>
constexpr reduction_launch_table<Rule::input_count, Counters>
make_reducer_launch_table(std::index_sequence<Types...> types) noexcept;

} // namespace cuda
} // namespace rexlib

#include "reducer_reduction_launch.inl"
