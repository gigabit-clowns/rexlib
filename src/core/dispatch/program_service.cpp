// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/dispatch/program_service.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_builder.hpp>
#include <rexlib/core/exceptions/unsupported_operation_error.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/operation/operation_id.hpp>
#include <rexlib/core/operation/operation_signature.hpp>

#include <core/config.hpp>
#include <core/find_most_suitable_backend.hpp>

#include <boost/container/small_vector.hpp>

#include <cstddef>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace rexlib
{

namespace
{

template <std::size_t N>
boost::container::small_vector<operand_specification, N>
make_specifications(
	span<const operand_descriptor> descriptors,
	std::integral_constant<std::size_t, N> /*small_cap_tag*/
)
{
	boost::container::small_vector<operand_specification, N> result;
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

/**
 * @brief Check the operands of an operation against its signature.
 *
 * @throws std::invalid_argument When the signature does not accept them.
 * @throws std::out_of_range When the operation names an axis beyond the rank
 * of the operands.
 */
void check_arguments(
	const operation &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
)
{
	const auto outputs = make_specifications(
		output_descriptors,
		std::integral_constant<
			std::size_t,
			REXLIB_SMALL_OUTPUT_OPERAND_COUNT
		>()
	);
	const auto inputs = make_specifications(
		input_descriptors,
		std::integral_constant<
			std::size_t,
			REXLIB_SMALL_INPUT_OPERAND_COUNT
		>()
	);
	operation.get_signature().accept(
		operation.get_descriptor(),
		make_span(outputs.data(), outputs.size()),
		make_span(inputs.data(), inputs.size())
	);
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
		check_arguments(operation, output_descriptors, input_descriptors);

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

private:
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
