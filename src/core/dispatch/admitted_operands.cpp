// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/dispatch/admitted_operands.hpp>

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/operation/operation_arity.hpp>
#include <rexlib/core/operation/operation_descriptor.hpp>
#include <rexlib/core/operation/operation_signature.hpp>

#include <core/config.hpp>

#include <sstream>
#include <stdexcept>
#include <utility>

#include <boost/container/small_vector.hpp>

namespace rexlib
{

namespace
{

using output_specifications = boost::container::small_vector<
	operand_specification,
	REXLIB_SMALL_OUTPUT_OPERAND_COUNT
>;
using input_specifications = boost::container::small_vector<
	operand_specification,
	REXLIB_SMALL_INPUT_OPERAND_COUNT
>;

// The counts are checked first, so that the signature is only ever handed as
// many operands as it takes.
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

template <typename Specifications>
Specifications make_specifications(span<const operand_descriptor> descriptors)
{
	Specifications result;
	result.reserve(descriptors.size());
	for (const auto &descriptor : descriptors)
	{
		result.push_back(
			operand_specification::from_descriptor(
				descriptor.get_array_descriptor()
			)
		);
	}
	return result;
}

} // anonymous namespace

admitted_operands::admitted_operands(
	const operation &operation,
	std::vector<operand_descriptor> outputs,
	std::vector<operand_descriptor> inputs
) noexcept
	: m_operation(&operation)
	, m_outputs(std::move(outputs))
	, m_inputs(std::move(inputs))
{
}

admitted_operands admitted_operands::admit(
	const operation &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
)
{
	check_arity(
		operation,
		output_descriptors.size(),
		input_descriptors.size()
	);

	const auto outputs =
		make_specifications<output_specifications>(output_descriptors);
	const auto inputs =
		make_specifications<input_specifications>(input_descriptors);
	operation.get_signature().accept(
		operation.get_descriptor(),
		make_span(outputs.data(), outputs.size()),
		make_span(inputs.data(), inputs.size())
	);

	return admitted_operands(
		operation,
		std::vector<operand_descriptor>(
			output_descriptors.begin(),
			output_descriptors.end()
		),
		std::vector<operand_descriptor>(
			input_descriptors.begin(),
			input_descriptors.end()
		)
	);
}

admitted_operands admitted_operands::deduce(
	const operation &operation,
	span<const operand_descriptor* const> supplied_outputs,
	span<const operand_descriptor> input_descriptors,
	const memory_resource *deduced_output_resource
)
{
	const auto n_outputs = supplied_outputs.size();
	check_arity(operation, n_outputs, input_descriptors.size());

	const auto &signature = operation.get_signature();
	const auto &descriptor = operation.get_descriptor();

	const auto inputs =
		make_specifications<input_specifications>(input_descriptors);
	output_specifications canonical_outputs(n_outputs);
	signature.deduce(
		descriptor,
		make_span(canonical_outputs.data(), n_outputs),
		make_span(inputs.data(), inputs.size())
	);

	std::vector<operand_descriptor> outputs;
	outputs.reserve(n_outputs);
	bool supplied_any = false;
	for (std::size_t i = 0; i < n_outputs; ++i)
	{
		if (supplied_outputs[i])
		{
			outputs.push_back(*supplied_outputs[i]);
			supplied_any = true;
			continue;
		}

		const auto &canonical_output = canonical_outputs[i];

		// A rule whose output type is free leaves it undetermined for a
		// supplied output to settle. With nothing supplied there is nothing
		// to settle it, and sizing a buffer from an unknown type would
		// allocate whatever get_size() happens to return.
		if (canonical_output.get_data_type() == numerical_type::unknown)
		{
			std::ostringstream oss;
			oss << descriptor << ": the data type of output operand "
				<< describe_operand(descriptor, i, true)
				<< " is not determined by the inputs, so it must be "
				<< "supplied as a pre-allocated output.";
			throw std::invalid_argument(oss.str());
		}

		outputs.emplace_back(
			strided_layout::make_contiguous_layout(
				make_span(canonical_output.get_shape())
			),
			canonical_output.get_data_type(),
			deduced_output_resource
		);
	}

	// What the signature deduced it admits; only what was supplied is left
	// to decide.
	if (supplied_any)
	{
		const auto output_specs = make_specifications<output_specifications>(
			make_span(outputs.data(), outputs.size())
		);
		signature.accept(
			descriptor,
			make_span(output_specs.data(), output_specs.size()),
			make_span(inputs.data(), inputs.size())
		);
	}

	return admitted_operands(
		operation,
		std::move(outputs),
		std::vector<operand_descriptor>(
			input_descriptors.begin(),
			input_descriptors.end()
		)
	);
}

span<const operand_descriptor> admitted_operands::get_outputs() const noexcept
{
	return make_span(m_outputs.data(), m_outputs.size());
}

span<const operand_descriptor> admitted_operands::get_inputs() const noexcept
{
	return make_span(m_inputs.data(), m_inputs.size());
}

bool admitted_operands::is_admitted_by(
	const operation &operation
) const noexcept
{
	return m_operation == &operation;
}

} // namespace rexlib
