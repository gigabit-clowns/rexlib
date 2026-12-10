// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/operation/resolve_operands.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/operation/operation_arity.hpp>
#include <rexlib/core/operation/operation_descriptor.hpp>
#include <rexlib/core/operation/operation_signature.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <cstddef>
#include <sstream>
#include <stdexcept>

namespace rexlib
{

namespace
{

void check_arity(
	const operation &operation,
	std::size_t output_count,
	std::size_t input_count
)
{
	const auto arity = operation.get_signature().get_arity();
	if (
		output_count != arity.get_output_count() ||
		input_count != arity.get_input_count()
	)
	{
		std::ostringstream oss;
		oss << operation.get_descriptor() << ": "
			<< arity.get_output_count() << " output(s) and "
			<< arity.get_input_count() << " input(s) were expected, but "
			<< output_count << " and " << input_count << " were given.";
		throw std::invalid_argument(oss.str());
	}
}

} // anonymous namespace

void resolve_operands(
	const operation &operation,
	span<const operand_specification* const> supplied_outputs,
	span<const operand_specification> inputs,
	span<operand_specification> outputs
)
{
	const auto n_outputs = supplied_outputs.size();
	REXLIB_ASSERT(outputs.size() == n_outputs);
	check_arity(operation, n_outputs, inputs.size());

	const auto &signature = operation.get_signature();
	const auto &descriptor = operation.get_descriptor();

	bool supplied_all = true;
	bool supplied_any = false;
	for (const auto *supplied : supplied_outputs)
	{
		supplied_all = supplied_all && supplied;
		supplied_any = supplied_any || supplied;
	}

	if (!supplied_all)
	{
		signature.deduce(descriptor, outputs, inputs);
	}

	for (std::size_t i = 0; i < n_outputs; ++i)
	{
		if (supplied_outputs[i])
		{
			outputs[i] = *supplied_outputs[i];
		}
		// A rule whose output type is free leaves it undetermined for a
		// supplied output to settle. With nothing supplied there is nothing
		// to settle it, and no output can be made of an unknown type.
		else if (outputs[i].get_data_type() == numerical_type::unknown)
		{
			std::ostringstream oss;
			oss << descriptor << ": the data type of output operand "
				<< describe_operand(descriptor, i, true)
				<< " is not determined by the inputs, so it must be "
				<< "supplied as a pre-allocated output.";
			throw std::invalid_argument(oss.str());
		}
	}

	if (supplied_any)
	{
		signature.accept(
			descriptor,
			span<const operand_specification>(outputs.data(), n_outputs),
			inputs
		);
	}
}

} // namespace rexlib
