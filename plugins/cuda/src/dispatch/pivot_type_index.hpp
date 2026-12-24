// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/type_rule/type_pivot_source.hpp>
#include <rexlib/core/operation/type_rule/type_rule_operand_types.hpp>
#include <rexlib/core/operation/type_rule/type_rule_pivots_in_domain.hpp>

#include <cstddef>
#include <type_traits>

namespace rexlib
{
namespace cuda
{

namespace detail
{

/**
 * @brief The element type the one pivot of a type rule takes.
 *
 * @tparam Rule The operand_type_rule.
 * @tparam Outputs type_list of the element types of the outputs.
 * @tparam Inputs type_list of the element types of the inputs.
 */
template <typename Rule, typename Outputs, typename Inputs>
struct pivot_element_type
{
	static_assert(
		Rule::pivot_count == 1,
		"The type rule of the operation must have one pivot."
	);

private:
	using pivot =
		typename type_list_element<0, typename Rule::pivot_list_type>::type;

	static_assert(
		pivot::source != type_pivot_source::operation,
		"An operand must supply the pivot of the type rule."
	);

public:
	using type = typename type_list_element<
		pivot::index,
		typename std::conditional<
			pivot::source == type_pivot_source::input,
			Inputs,
			Outputs
		>::type
	>::type;
};

/**
 * @brief Whether operands of given element types follow a type rule of one
 * pivot.
 *
 * @tparam Rule The operand_type_rule.
 * @tparam Outputs type_list of the element types of the outputs.
 * @tparam Inputs type_list of the element types of the inputs.
 */
template <typename Rule, typename Outputs, typename Inputs>
struct follows_type_rule
{
private:
	using pivots =
		type_list<typename pivot_element_type<Rule, Outputs, Inputs>::type>;

public:
	/// True if the rule admits the pivot and gives the operands their types.
	static constexpr bool value =
		type_rule_pivots_in_domain<
			typename Rule::pivot_list_type,
			pivots
		>::value &&
		std::is_same<
			type_rule_operand_types_t<
				typename Rule::output_slot_list_type,
				pivots
			>,
			Outputs
		>::value &&
		std::is_same<
			type_rule_operand_types_t<
				typename Rule::input_slot_list_type,
				pivots
			>,
			Inputs
		>::value;
};

/**
 * @brief The position of the entry of operands of given element types in the
 * launch table of the alternatives of a type rule.
 *
 * The last alternative is taken for the one the operands follow when none
 * before it is.
 *
 * @tparam Alternatives type_list of the alternatives.
 * @tparam Outputs type_list of the element types of the outputs.
 * @tparam Inputs type_list of the element types of the inputs.
 */
template <typename Alternatives, typename Outputs, typename Inputs>
struct launch_table_index;

template <typename Last, typename Outputs, typename Inputs>
struct launch_table_index<type_list<Last>, Outputs, Inputs>
{
	static constexpr std::size_t value = static_cast<std::size_t>(
		numerical_type_of<
			typename pivot_element_type<Last, Outputs, Inputs>::type
		>::value
	);
};

template <
	typename First, typename Second, typename... Rest,
	typename Outputs,
	typename Inputs
>
struct launch_table_index<type_list<First, Second, Rest...>, Outputs, Inputs>
{
	static constexpr std::size_t value =
		follows_type_rule<First, Outputs, Inputs>::value
			? launch_table_index<type_list<First>, Outputs, Inputs>::value
			: static_cast<std::size_t>(numerical_type::count) +
				launch_table_index<
					type_list<Second, Rest...>,
					Outputs,
					Inputs
				>::value;
};

} // namespace detail

/**
 * @brief The position, in a launch table, of the element type that the one
 * pivot of a type rule takes.
 *
 * A launch table holds one launcher for each element type of the pivot, in
 * the order of numerical_type. The pivot takes the element type of the
 * operand that supplies it. The table of a rule with alternatives holds as
 * many launchers for each of them, one alternative after the other, and the
 * position is among those of the one the operands follow.
 *
 * @tparam Rule The type rule. It has one pivot, which an operand supplies,
 * and so does each of its alternatives.
 * @tparam Outputs type_list of the element types of the outputs.
 * @tparam Inputs type_list of the element types of the inputs.
 */
template <typename Rule, typename Outputs, typename Inputs>
struct pivot_type_index
{
	/// The position of the element type of the pivot.
	static constexpr std::size_t value = detail::launch_table_index<
		typename Rule::alternative_list_type,
		Outputs,
		Inputs
	>::value;
};

} // namespace cuda
} // namespace rexlib
