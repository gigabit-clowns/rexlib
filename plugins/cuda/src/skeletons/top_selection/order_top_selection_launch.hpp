// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "order_top_selection_launchers.hpp"

#include "../../loops/top_selection_launch.hpp"
#include "../../numerical/element_types.hpp"

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/type_rule/type_rule_pivots_in_domain.hpp>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Make the launchers of a selection for an element type of the
 * pivot that a type rule admits.
 *
 * @tparam Order The order of the selection.
 * @tparam Pivot The element type of the pivot, that of the input.
 * @return top_selection_launcher The launchers over the storage type of
 * @p Pivot.
 */
template <typename Order, typename Pivot>
constexpr top_selection_launcher make_order_top_selection_launcher(
	std::true_type admitted
) noexcept;

/**
 * @brief Make no launchers, for an element type of the pivot that a type
 * rule does not admit.
 *
 * @return top_selection_launcher Launchers without launch functions.
 */
template <typename Order, typename Pivot>
constexpr top_selection_launcher make_order_top_selection_launcher(
	std::false_type admitted
) noexcept;

/**
 * @brief Make the launchers of a selection by a portable order for a type
 * rule.
 *
 * @tparam Rule The type rule. It has one pivot.
 * @tparam Order The order of the selection.
 * @tparam Types The index of every element type, in the order of
 * numerical_type.
 * @return top_selection_launch_table One launcher for each element type the
 * rule admits for its pivot, none for the others.
 */
template <typename Rule, typename Order, std::size_t... Types>
constexpr top_selection_launch_table make_order_top_selection_launch_table(
	std::index_sequence<Types...> types
) noexcept;

} // namespace cuda
} // namespace rexlib

#include "order_top_selection_launch.inl"
