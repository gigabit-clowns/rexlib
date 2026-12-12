// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "reducer_scan_launchers.hpp"

#include "../reduction/reducer_reduction_launch.hpp"

#include "../../loops/scan_launch.hpp"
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
 * @brief Get the launchers of a scan with a portable reducer over operands
 * of given element types.
 *
 * @tparam Reducer The reducer.
 * @tparam Out The element type of the output.
 * @tparam In The element type of the input.
 * @return scan_launcher The reduction of the chunks and the scan pass,
 * over the storage types of the operands.
 */
template <typename Reducer, typename Out, typename In>
constexpr scan_launcher get_reducer_scan_launcher(
	type_list<Out> output_element_types,
	type_list<In> input_element_types
) noexcept;

/**
 * @brief Make the launchers of a scan for an element type of the pivot that
 * a type rule admits.
 *
 * @tparam Rule The type rule. It has one pivot, one output and one input.
 * @tparam Reducer The reducer.
 * @tparam Pivot The element type of the pivot.
 * @return scan_launcher The launchers over the operand types the rule
 * gives for @p Pivot.
 */
template <typename Rule, typename Reducer, typename Pivot>
constexpr scan_launcher make_reducer_scan_launcher(
	std::true_type admitted
) noexcept;

/**
 * @brief Make no launchers, for an element type of the pivot that a type
 * rule does not admit.
 *
 * @return scan_launcher Launchers without launch functions.
 */
template <typename Rule, typename Reducer, typename Pivot>
constexpr scan_launcher make_reducer_scan_launcher(
	std::false_type admitted
) noexcept;

/**
 * @brief Make the launchers of a scan with a portable reducer for a type
 * rule.
 *
 * @tparam Rule The type rule. It has one pivot, one output and one input.
 * @tparam Reducer The reducer.
 * @tparam Types The index of every element type, in the order of
 * numerical_type.
 * @return scan_launch_table One launcher for each element type the rule
 * admits for its pivot, none for the others.
 */
template <typename Rule, typename Reducer, std::size_t... Types>
constexpr scan_launch_table make_reducer_scan_launch_table(
	std::index_sequence<Types...> types
) noexcept;

} // namespace cuda
} // namespace rexlib

#include "reducer_scan_launch.inl"
