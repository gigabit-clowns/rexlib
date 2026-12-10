// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/dispatch/program_service.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/output_placement.hpp>
#include <rexlib/core/dispatch/program_builder.hpp>
#include <rexlib/core/exceptions/unsupported_operation_error.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/operation/operation_id.hpp>
#include <rexlib/core/operation/resolve_operands.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <core/config.hpp>
#include <core/find_most_suitable_backend.hpp>

#include <cstddef>
#include <vector>
#include <unordered_map>

#include <boost/container/small_vector.hpp>

namespace rexlib
{

namespace
{

using output_specifications = boost::container::small_vector<
	operand_specification,
	REXLIB_SMALL_OUTPUT_OPERAND_COUNT
>;
using supplied_specifications = boost::container::small_vector<
	const operand_specification*,
	REXLIB_SMALL_OUTPUT_OPERAND_COUNT
>;
using input_specifications = boost::container::small_vector<
	operand_specification,
	REXLIB_SMALL_INPUT_OPERAND_COUNT
>;

operand_specification specify(const operand_descriptor &descriptor)
{
	return operand_specification::from_descriptor(
		descriptor.get_array_descriptor()
	);
}

input_specifications specify_inputs(span<const operand_descriptor> inputs)
{
	input_specifications result;
	result.reserve(inputs.size());
	for (const auto &input : inputs)
	{
		result.push_back(specify(input));
	}
	return result;
}

// The specification of every output supplied, and a pointer to it per
// output, null for those to deduce.
void specify_supplied_outputs(
	span<const operand_descriptor* const> supplied_outputs,
	output_specifications &specifications,
	supplied_specifications &supplied
)
{
	const auto n = supplied_outputs.size();
	specifications.reserve(n); // So that the pointers taken below stay valid.
	supplied.reserve(n);
	for (const auto *output : supplied_outputs)
	{
		if (output)
		{
			specifications.push_back(specify(*output));
			supplied.push_back(&specifications.back());
		}
		else
		{
			supplied.push_back(nullptr);
		}
	}
}

} // anonymous namespace

class program_service::implementation
{
public:
	bool register_builder(
		std::unique_ptr<program_builder> builder
	)
	{
		REXLIB_ASSERT(builder);
		const auto &op_id = builder->get_operation_id();
		m_builders[op_id].push_back(std::move(builder));
		return true;
	}

	program_builder* get_most_suitable_builder(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue
	) const
	{
		const auto op_id = operation.get_id();
		const auto ite1 = m_builders.find(op_id);
		if (ite1 == m_builders.end())
		{
			return nullptr;
		}

		const auto &available_backends = ite1->second;
		const auto ite2 = find_most_suitable_backend(
			available_backends.begin(),
			available_backends.end(),
			[&operation, &output_descriptors, &input_descriptors, &queue]
			(const auto &item)
			{
				return item->get_suitability(
					operation,
					output_descriptors,
					input_descriptors,
					queue
				);
			}
		);

		if (ite2 == available_backends.cend())
		{
			return nullptr;
		}

		return ite2->get();
	}

	bool is_supported(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue
	) const
	{
		return get_most_suitable_builder(
			operation,
			output_descriptors,
			input_descriptors,
			queue
		) != nullptr;
	}

	std::shared_ptr<program> build(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue,
		program_cache *cache
	) const
	{
		const auto n_outputs = output_descriptors.size();
		output_specifications outputs;
		outputs.reserve(n_outputs);
		supplied_specifications supplied;
		supplied.reserve(n_outputs);
		for (const auto &output : output_descriptors)
		{
			outputs.push_back(specify(output));
			supplied.push_back(&outputs.back());
		}
		const auto inputs = specify_inputs(input_descriptors);
		output_specifications resolved(n_outputs);
		resolve_operands(
			operation,
			make_span(supplied.data(), supplied.size()),
			make_span(inputs.data(), inputs.size()),
			make_span(resolved.data(), resolved.size())
		);

		return build_admitted(
			operation,
			output_descriptors,
			input_descriptors,
			queue,
			cache
		);
	}

	std::shared_ptr<program> build(
		const operation &operation,
		span<const operand_descriptor* const> supplied_outputs,
		span<const operand_descriptor> input_descriptors,
		const output_placement &placement,
		span<operand_descriptor> output_descriptors,
		command_queue &queue,
		program_cache *cache
	) const
	{
		const auto n_outputs = supplied_outputs.size();
		REXLIB_ASSERT(output_descriptors.size() == n_outputs);

		output_specifications supplied_storage;
		supplied_specifications supplied;
		specify_supplied_outputs(
			supplied_outputs,
			supplied_storage,
			supplied
		);
		const auto inputs = specify_inputs(input_descriptors);
		output_specifications resolved(n_outputs);
		resolve_operands(
			operation,
			make_span(supplied.data(), supplied.size()),
			make_span(inputs.data(), inputs.size()),
			make_span(resolved.data(), resolved.size())
		);

		// Only admitted outputs are placed.
		for (std::size_t i = 0; i < n_outputs; ++i)
		{
			output_descriptors[i] = supplied_outputs[i]
				? *supplied_outputs[i]
				: placement.place(i, resolved[i]);
		}

		return build_admitted(
			operation,
			output_descriptors,
			input_descriptors,
			queue,
			cache
		);
	}

private:
	std::shared_ptr<program> build_admitted(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue,
		program_cache *cache
	) const
	{
		const auto *builder = get_most_suitable_builder(
			operation,
			output_descriptors,
			input_descriptors,
			queue
		);

		if (!builder)
		{
			throw unsupported_operation_error(
				"Could not find a suitable operation program builder for the "
				"requested operation"
			);
		}

		return builder->build(
			operation,
			output_descriptors,
			input_descriptors,
			queue,
			cache
		);
	}

	std::unordered_map<
		operation_id,
		std::vector<std::unique_ptr<program_builder>>
	> m_builders;

};

program_service::program_service() noexcept = default;
program_service::~program_service() = default;

bool program_service::register_builder(
	std::unique_ptr<program_builder> builder
)
{
	if (!builder)
	{
		return false;
	}

	return create_if_null().register_builder(std::move(builder));
}

bool program_service::is_supported(
	const operation &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	command_queue &queue
) const
{
	return get_implementation().is_supported(
		operation,
		output_descriptors,
		input_descriptors,
		queue
	);
}

std::shared_ptr<program>
program_service::build(
	const operation &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	command_queue &queue,
	program_cache *cache
) const
{
	return get_implementation().build(
		operation,
		output_descriptors,
		input_descriptors,
		queue,
		cache
	);
}

std::shared_ptr<program>
program_service::build(
	const operation &operation,
	span<const operand_descriptor* const> supplied_outputs,
	span<const operand_descriptor> input_descriptors,
	const output_placement &placement,
	span<operand_descriptor> output_descriptors,
	command_queue &queue,
	program_cache *cache
) const
{
	return get_implementation().build(
		operation,
		supplied_outputs,
		input_descriptors,
		placement,
		output_descriptors,
		queue,
		cache
	);
}

program_service::implementation&
program_service::create_if_null()
{
	if (!m_implementation)
	{
		m_implementation = std::make_unique<implementation>();
	}

	return *m_implementation;
}

const program_service::implementation&
program_service::get_implementation() const noexcept
{
	static const implementation empty_implementation;
	return m_implementation ? *m_implementation : empty_implementation;
}

} // namespace rexlib
