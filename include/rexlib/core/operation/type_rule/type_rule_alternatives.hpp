// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/type_rule/type_rule_accessors.hpp>
#include <rexlib/core/platform/constexpr.hpp>

#include <cstddef>
#include <type_traits>

namespace rexlib
{

namespace detail
{

template <std::size_t OutputCount, std::size_t InputCount, typename... Rules>
struct rules_describe_operand_counts;

template <std::size_t OutputCount, std::size_t InputCount>
struct rules_describe_operand_counts<OutputCount, InputCount>
	: std::true_type
{
};

template <
	std::size_t OutputCount, std::size_t InputCount,
	typename Head, typename... Tail
>
struct rules_describe_operand_counts<OutputCount, InputCount, Head, Tail...>
	: std::integral_constant<
		bool,
		Head::output_count == OutputCount &&
		Head::input_count == InputCount &&
		rules_describe_operand_counts<OutputCount, InputCount, Tail...>::value
	>
{
};

template <typename... Rules>
struct any_rule_requires_parameters;

template <>
struct any_rule_requires_parameters<>
	: std::false_type
{
};

template <typename Head, typename... Tail>
struct any_rule_requires_parameters<Head, Tail...>
	: std::integral_constant<
		bool,
		Head::requires_parameters ||
		any_rule_requires_parameters<Tail...>::value
	>
{
};

} // namespace detail

/**
 * @brief Typing rule for operands that follow one of several rules.
 *
 * The operands are admitted when one of the alternatives admits them, and
 * have the types it gives them. The first alternative that admits them is the
 * one they follow. Every alternative keeps its own pivots, so a backend
 * dispatches the sum of their domains and not the product.
 *
 * It takes the place of an operand_type_rule in the declaration of an
 * operation.
 *
 * @tparam First The first operand_type_rule.
 * @tparam Rest The other ones. All describe as many outputs and inputs as
 * @p First, and none reads values of the operation instance.
 *
 * @see operand_type_rule
 */
template <typename First, typename... Rest>
struct type_rule_alternatives
{
	using alternative_list_type = type_list<First, Rest...>;

	static REXLIB_CONST_CONSTEXPR std::size_t output_count =
		First::output_count;
	static REXLIB_CONST_CONSTEXPR std::size_t input_count =
		First::input_count;

	/**
	 * @brief Whether the rule reads values of the operation instance.
	 */
	static REXLIB_CONST_CONSTEXPR bool requires_parameters = false;

	static_assert(
		detail::rules_describe_operand_counts<
			First::output_count,
			First::input_count,
			Rest...
		>::value,
		"The alternatives of a typing rule describe different numbers of "
		"operands."
	);

	static_assert(
		!detail::any_rule_requires_parameters<First, Rest...>::value,
		"An alternative of a typing rule reads values of the operation "
		"instance."
	);
};

/**
 * @brief The data types alternatives read from the parameters of an
 * operation instance, which are none.
 */
template <typename First, typename... Rest>
struct type_rule_accessors<type_rule_alternatives<First, Rest...>>
	: type_rule_accessors<First>
{
};

} // namespace rexlib
