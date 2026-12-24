// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "functor_element.hpp"
#include "functor_elementwise_launchers.hpp"

#include "../../loops/elementwise_launch.hpp"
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
 * @brief Launch a portable functor over the elements of operands of given
 * storage types.
 *
 * An @ref elementwise_launcher.
 *
 * @tparam Functor The functor.
 * @tparam Outputs type_list of the storage type of each output.
 * @tparam Inputs type_list of the storage type of each input.
 * @tparam Indices Number of indices the functor is invoked with.
 */
template <
	typename Functor,
	typename Outputs,
	typename Inputs,
	std::size_t Indices
>
void launch_functor_elementwise(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<
		type_list_size<Outputs>::value + type_list_size<Inputs>::value +
		Indices
	> &layout,
	const std::array<void*, type_list_size<Outputs>::value> &outputs,
	const std::array<const void*, type_list_size<Inputs>::value> &inputs
);

/**
 * @brief Get the launcher of a portable functor over operands of given
 * element types.
 *
 * @tparam Functor The functor.
 * @tparam Indices Number of indices the functor is invoked with.
 * @tparam Outs The element type of each output.
 * @tparam Ins The element type of each input.
 * @return elementwise_launcher The launcher over their storage types.
 */
template <
	typename Functor,
	std::size_t Indices,
	typename... Outs,
	typename... Ins
>
constexpr elementwise_launcher<sizeof...(Outs), sizeof...(Ins), Indices>
get_functor_launcher(
	type_list<Outs...> output_element_types,
	type_list<Ins...> input_element_types
) noexcept;

/**
 * @brief Make the launcher of a portable functor for an element type of the
 * pivot that a type rule admits.
 *
 * @tparam Rule The type rule. It has one pivot.
 * @tparam Functor The functor.
 * @tparam Indices Number of indices the functor is invoked with.
 * @tparam Pivot The element type of the pivot.
 * @return elementwise_launcher The launcher over the operand types the rule
 * gives for @p Pivot.
 */
template <typename Rule, typename Functor, std::size_t Indices, typename Pivot>
constexpr elementwise_launcher<Rule::output_count, Rule::input_count, Indices>
make_functor_launcher(std::true_type admitted) noexcept;

/**
 * @brief Make no launcher, for an element type of the pivot that a type
 * rule does not admit.
 *
 * @return elementwise_launcher Null.
 */
template <typename Rule, typename Functor, std::size_t Indices, typename Pivot>
constexpr elementwise_launcher<Rule::output_count, Rule::input_count, Indices>
make_functor_launcher(std::false_type admitted) noexcept;

/**
 * @brief Make the launcher of a portable functor for an entry of the launch
 * table of a type rule.
 *
 * @tparam Rule The type rule. It has one pivot, or alternatives of one pivot
 * each.
 * @tparam Functor The functor.
 * @tparam Indices Number of indices the functor is invoked with.
 * @tparam Entry The position of the entry: the element types, in the order of
 * numerical_type, once per alternative.
 * @return elementwise_launcher The launcher for the element type of the
 * pivot of the alternative, or null if the alternative does not admit it.
 */
template <
	typename Rule,
	typename Functor,
	std::size_t Indices,
	std::size_t Entry
>
constexpr elementwise_launcher<Rule::output_count, Rule::input_count, Indices>
make_functor_launch_table_entry() noexcept;

/**
 * @brief Make the launchers of a portable functor for a type rule.
 *
 * @tparam Rule The type rule. It has one pivot, or alternatives of one pivot
 * each.
 * @tparam Functor The functor.
 * @tparam Indices Number of indices the functor is invoked with.
 * @tparam Entries The position of every entry of the table.
 * @return elementwise_launch_table One launcher for each element type each
 * alternative of the rule admits for its pivot, null for the others.
 */
template <
	typename Rule,
	typename Functor,
	std::size_t Indices,
	std::size_t... Entries
>
constexpr elementwise_launch_table<
	Rule::output_count,
	Rule::input_count,
	Indices,
	type_list_size<typename Rule::alternative_list_type>::value
>
make_functor_launch_table(std::index_sequence<Entries...> entries) noexcept;

} // namespace cuda
} // namespace rexlib

#include "functor_elementwise_launch.inl"
