// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <catch2/catch_test_macros.hpp>

#include <skeletons/elementwise/functor_elementwise_launchers.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation_signature.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Check that the launchers of an operation that a portable functor
 * computes are those of the element types the operation takes.
 *
 * For an operation whose inputs all take the type of the pivot of its type
 * rule: there must be a launcher for an element type exactly when the
 * operation deduces its outputs for inputs of that type and the type
 * dispatch of the rule takes them.
 *
 * @tparam Op The operation. Default constructible.
 * @tparam Functor The functor.
 * @return std::size_t The number of launchers.
 */
template <typename Op, typename Functor>
std::size_t check_functor_launch_table()
{
	const Op operation;
	const auto &table = functor_elementwise_launchers<Op, Functor>::get();

	std::size_t count = 0;
	for (std::size_t type = 0; type < table.size(); ++type)
	{
		const auto pivot = static_cast<numerical_type>(type);
		INFO( to_string(pivot) );

		std::vector<operand_specification> outputs(Op::output_operand_count);
		const std::vector<operand_specification> inputs(
			Op::input_operand_count,
			operand_specification({}, pivot)
		);
		bool is_taken = true;
		try
		{
			operation.get_signature().deduce(
				operation.get_descriptor(),
				make_span(outputs),
				make_span(inputs)
			);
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
			const std::vector<numerical_type> input_types(
				Op::input_operand_count,
				pivot
			);
			is_taken =
				rule_type_dispatch<typename Op::type_rule_type>::is_supported(
					make_span(output_types),
					make_span(input_types)
				);
		}

		CHECK( (table[type] != nullptr) == is_taken );
		count += table[type] != nullptr ? 1 : 0;
	}

	return count;
}

} // namespace cuda
} // namespace rexlib
