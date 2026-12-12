// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/type_rule/type_pivot_source.hpp>

#include <cstddef>
#include <type_traits>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The position, in a launch table, of the element type that the one
 * pivot of a type rule takes.
 *
 * A launch table holds one launcher for each element type of the pivot, in
 * the order of numerical_type. The pivot takes the element type of the
 * operand that supplies it.
 *
 * @tparam Rule The type rule. It has one pivot, which an operand supplies.
 * @tparam Outputs type_list of the element types of the outputs.
 * @tparam Inputs type_list of the element types of the inputs.
 */
template <typename Rule, typename Outputs, typename Inputs>
struct pivot_type_index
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

	using pivot_element_type = typename type_list_element<
		pivot::index,
		typename std::conditional<
			pivot::source == type_pivot_source::input,
			Inputs,
			Outputs
		>::type
	>::type;

public:
	/// The position of the element type of the pivot.
	static constexpr std::size_t value = static_cast<std::size_t>(
		numerical_type_of<pivot_element_type>::value
	);
};

} // namespace cuda
} // namespace rexlib
