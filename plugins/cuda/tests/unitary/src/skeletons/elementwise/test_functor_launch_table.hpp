// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <catch2/catch_test_macros.hpp>

#include <skeletons/elementwise/functor_elementwise_launchers.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation_signature.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <rexlib/core/operation/type_rule/type_pivot_source.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Tell whether an entry of a launch table holds a launcher.
 *
 * Tables whose entries are not plain pointers add an overload beside their
 * entry type.
 *
 * @tparam Launch The type of the launch function.
 * @param launch The entry.
 * @return true If there is a launcher.
 */
template <typename Launch>
bool has_launcher(Launch *launch) noexcept
{
	return launch != nullptr;
}

/**
 * @brief Check that the entries of a launch table are those of the element
 * types its operation takes.
 *
 * There must be an entry for an element type exactly when the operation
 * deduces its outputs for the operands that follow from the pivot of its
 * type rule taking that type, accepts the output that is the pivot with
 * that type, and the type dispatch of the rule takes them with @p Support.
 *
 * @tparam Support The predicate of the backend over the pivot, every type
 * by default.
 * @tparam Op The operation. Its type rule has one pivot.
 * @tparam Table The table: an array with one entry per element type, for
 * which @ref has_launcher tells whether it holds a launcher.
 * @tparam InputTypes Called with the type of the pivot, returns the type of
 * each input as a `std::vector<numerical_type>`.
 * @param operation The operation.
 * @param table The table.
 * @param make_input_types Gives the types of the inputs.
 * @param input_extents The extents of each input, in the order of the
 * inputs.
 * @return std::size_t The number of entries.
 */
template <
	template <typename...> class Support = rule_always_supported,
	typename Op,
	typename Table,
	typename InputTypes
>
std::size_t check_launch_table_of_inputs(
	const Op &operation,
	const Table &table,
	InputTypes make_input_types,
	const std::vector<std::vector<std::size_t>> &input_extents
)
{
	using pivot_type = typename type_list_element<
		0,
		typename Op::type_rule_type::pivot_list_type
	>::type;

	std::size_t count = 0;
	for (std::size_t type = 0; type < table.size(); ++type)
	{
		const auto pivot = static_cast<numerical_type>(type);
		INFO( to_string(pivot) );

		const std::vector<numerical_type> input_types = make_input_types(pivot);
		std::vector<operand_specification> outputs(Op::output_operand_count);
		std::vector<operand_specification> inputs;
		for (std::size_t input = 0; input < input_types.size(); ++input)
		{
			inputs.emplace_back(input_extents.at(input), input_types[input]);
		}
		bool is_taken = true;
		try
		{
			operation.get_signature().deduce(
				operation.get_descriptor(),
				make_span(outputs),
				make_span(inputs)
			);
			if (pivot_type::source == type_pivot_source::output)
			{
				// The inputs leave the type of such an output open: it is
				// supplied with the type of the pivot.
				outputs[pivot_type::index].set_data_type(pivot);
				operation.get_signature().accept(
					operation.get_descriptor(),
					make_span(outputs),
					make_span(inputs)
				);
			}
		}
		catch (const std::invalid_argument&)
		{
			is_taken = false;
		}
		if (is_taken)
		{
			std::vector<numerical_type> output_types;
			for (const auto &output : outputs)
			{
				output_types.push_back(output.get_data_type());
			}
			is_taken =
				rule_type_dispatch<
					typename Op::type_rule_type,
					Support
				>::is_supported(
					make_span(output_types),
					make_span(input_types)
				);
		}

		CHECK( has_launcher(table[type]) == is_taken );
		count += has_launcher(table[type]) ? 1 : 0;
	}

	return count;
}

/**
 * @brief Check that the entries of a launch table are those of the element
 * types its operation takes, every input of the same extents.
 *
 * As @ref check_launch_table_of_inputs.
 *
 * @param operation The operation.
 * @param table The table.
 * @param make_input_types Gives the types of the inputs.
 * @param extents The extents of every input, rank zero by default.
 * @return std::size_t The number of entries.
 */
template <
	template <typename...> class Support = rule_always_supported,
	typename Op,
	typename Table,
	typename InputTypes
>
std::size_t check_launch_table(
	const Op &operation,
	const Table &table,
	InputTypes make_input_types,
	const std::vector<std::size_t> &extents = {}
)
{
	const auto input_count = make_input_types(numerical_type::float32).size();
	return check_launch_table_of_inputs<Support>(
		operation,
		table,
		make_input_types,
		std::vector<std::vector<std::size_t>>(input_count, extents)
	);
}

/**
 * @brief Check that the launchers of an operation that a portable functor
 * computes are those of the element types the operation takes.
 *
 * @tparam Op The operation. Default constructible.
 * @tparam Functor The functor.
 * @tparam InputTypes Called with the type of the pivot, returns the type of
 * each input as a `std::vector<numerical_type>`.
 * @param make_input_types Gives the types of the inputs.
 * @return std::size_t The number of launchers.
 */
template <typename Op, typename Functor, typename InputTypes>
std::size_t check_functor_launch_table(InputTypes make_input_types)
{
	return check_launch_table(
		Op(),
		functor_elementwise_launchers<Op, Functor>::get(),
		make_input_types
	);
}

/**
 * @brief Check the launchers of an operation whose inputs all take the type
 * of the pivot of its type rule.
 *
 * @tparam Op The operation. Default constructible.
 * @tparam Functor The functor.
 * @return std::size_t The number of launchers.
 */
template <typename Op, typename Functor>
std::size_t check_functor_launch_table()
{
	return check_functor_launch_table<Op, Functor>(
		[] (numerical_type pivot)
		{
			return std::vector<numerical_type>(Op::input_operand_count, pivot);
		}
	);
}

} // namespace cuda
} // namespace rexlib
