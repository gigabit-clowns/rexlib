// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/operation/type_rule/type_rule_interpreter.hpp>

#include <core/operation/type_rule/type_rule_engine.hpp>

#include <rexlib/core/platform/assert.hpp>

#include <boost/container/small_vector.hpp>

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace rexlib
{

namespace
{

using data_type_buffer_type = boost::container::small_vector<numerical_type, 4>;

data_type_buffer_type gather_data_types(
	span<const operand_specification> operands
)
{
	data_type_buffer_type result;
	result.reserve(operands.size());
	for (const auto &operand : operands)
	{
		result.push_back(operand.get_data_type());
	}
	return result;
}

span<const numerical_type> view(const data_type_buffer_type &types) noexcept
{
	return make_span(types.data(), types.size());
}

/**
 * @brief Check that there is one operand per slot of a rule.
 */
type_rule_resolution check_operand_counts(
	const type_rule_descriptor &rule,
	std::size_t output_count,
	std::size_t input_count
) noexcept
{
	const auto output_slot_count = rule.get_output_slots().size();
	if (output_count != output_slot_count)
	{
		return type_rule_resolution::failure(
			type_rule_status::operand_count_mismatch,
			std::min(output_count, output_slot_count),
			true,
			numerical_type::unknown
		);
	}

	const auto input_slot_count = rule.get_input_slots().size();
	if (input_count != input_slot_count)
	{
		return type_rule_resolution::failure(
			type_rule_status::operand_count_mismatch,
			std::min(input_count, input_slot_count),
			false,
			numerical_type::unknown
		);
	}

	return type_rule_resolution();
}

/**
 * @brief Compute the data types of the outputs of one alternative.
 */
type_rule_resolution deduce_alternative(
	const type_rule_descriptor &rule,
	span<const numerical_type> operation_data_types,
	span<numerical_type> output_types,
	span<const numerical_type> input_types
) noexcept
{
	auto resolution =
		check_operand_counts(rule, output_types.size(), input_types.size());
	if (resolution)
	{
		resolution = resolve_pivots(
			rule.get_pivots(),
			input_types,
			operation_data_types
		);
	}
	if (resolution)
	{
		resolution = check_slots(
			rule.get_input_slots(),
			resolution,
			input_types,
			false
		);
	}
	if (resolution)
	{
		resolution = evaluate_slots(
			rule.get_output_slots(),
			resolution,
			output_types,
			true
		);
	}
	return resolution;
}

/**
 * @brief Resolve one alternative against the types of every operand.
 */
type_rule_resolution resolve_alternative(
	const type_rule_descriptor &rule,
	span<const numerical_type> operation_data_types,
	span<const numerical_type> output_types,
	span<const numerical_type> input_types
) noexcept
{
	auto resolution =
		check_operand_counts(rule, output_types.size(), input_types.size());
	if (resolution)
	{
		resolution = resolve_pivots(
			rule.get_pivots(),
			input_types,
			operation_data_types
		);
	}
	if (resolution)
	{
		resolution = bind_free_pivots(
			rule.get_pivots(),
			resolution,
			output_types
		);
	}
	if (resolution)
	{
		resolution = check_slots(
			rule.get_input_slots(),
			resolution,
			input_types,
			false
		);
	}
	if (resolution)
	{
		resolution = check_slots(
			rule.get_output_slots(),
			resolution,
			output_types,
			true
		);
	}
	return resolution;
}

/**
 * @brief Find the alternative operands follow.
 *
 * @tparam Resolve Called with an alternative, gives its resolution.
 * @param alternatives The alternatives, at least one.
 * @param resolve Resolves one of them.
 * @return type_rule_resolution The resolution of the first alternative that
 * admits the operands. If none does, that of the first one rejecting an
 * output, or of the first one.
 */
template <typename Resolve>
type_rule_resolution find_alternative(
	span<const type_rule_descriptor> alternatives,
	Resolve resolve
) noexcept
{
	type_rule_resolution rejection;
	for (std::size_t i = 0; i < alternatives.size(); ++i)
	{
		auto resolution = resolve(alternatives[i]);
		resolution.set_alternative(i);
		if (resolution)
		{
			return resolution;
		}

		const auto comes_first =
			resolution.is_output_operand() && !rejection.is_output_operand();
		if (i == 0 || comes_first)
		{
			rejection = resolution;
		}
	}

	return rejection;
}

} // anonymous namespace

type_rule_interpreter::type_rule_interpreter(
	const type_rule_descriptor &rule
) noexcept
	: m_alternatives(make_span(&rule, 1))
{
}

type_rule_interpreter::type_rule_interpreter(
	span<const type_rule_descriptor> alternatives
) noexcept
	: m_alternatives(alternatives)
{
	REXLIB_ASSERT(!m_alternatives.empty());
}

void type_rule_interpreter::check_instance(
	const operation_descriptor &descriptor,
	span<const numerical_type> operation_data_types
) const
{
	// Only a rule without alternatives reads data types of the instance.
	const auto pivots = m_alternatives[0].get_pivots();

	const auto read_count = static_cast<std::size_t>(std::count_if(
		pivots.begin(),
		pivots.end(),
		[] (const type_pivot_descriptor &pivot)
		{
			return pivot.get_source() == type_pivot_source::operation;
		}
	));

	if (operation_data_types.size() != read_count)
	{
		std::ostringstream oss;
		oss << descriptor << ": the operation supplies "
			<< operation_data_types.size() << " data types, but its typing "
			<< "rule reads " << read_count << ".";
		throw std::invalid_argument(oss.str());
	}

	std::size_t supplied = 0;
	for (const auto &pivot : pivots)
	{
		if (pivot.get_source() != type_pivot_source::operation)
		{
			continue;
		}

		const auto type = operation_data_types[supplied++];
		if (!is_domain_representable(type) ||
			!pivot.get_domain().contains(type))
		{
			std::ostringstream oss;
			oss << descriptor << ": the operation fixes data type " << type
				<< ", but this operation requires one of: "
				<< pivot.get_domain() << ".";
			throw std::invalid_argument(oss.str());
		}
	}
}

void type_rule_interpreter::deduce(
	const operation_descriptor &descriptor,
	span<const numerical_type> operation_data_types,
	span<operand_specification> canonical_outputs,
	span<const operand_specification> inputs
) const
{
	const auto input_types = gather_data_types(inputs);
	data_type_buffer_type output_types(
		canonical_outputs.size(),
		numerical_type::unknown
	);

	const auto resolution = find_alternative(
		m_alternatives,
		[&] (const type_rule_descriptor &rule) noexcept
		{
			return deduce_alternative(
				rule,
				operation_data_types,
				make_span(output_types.data(), output_types.size()),
				view(input_types)
			);
		}
	);
	if (!resolution)
	{
		throw_error(descriptor, resolution);
	}

	for (std::size_t i = 0; i < canonical_outputs.size(); ++i)
	{
		canonical_outputs[i].set_data_type(output_types[i]);
	}
}

void type_rule_interpreter::accept(
	const operation_descriptor &descriptor,
	span<const numerical_type> operation_data_types,
	span<const operand_specification> user_outputs,
	span<const operand_specification> inputs
) const
{
	const auto output_types = gather_data_types(user_outputs);
	const auto input_types = gather_data_types(inputs);

	const auto resolution = resolve(
		operation_data_types,
		view(output_types),
		view(input_types)
	);
	if (!resolution)
	{
		throw_error(descriptor, resolution);
	}
}

type_rule_resolution type_rule_interpreter::resolve(
	span<const numerical_type> operation_data_types,
	span<const numerical_type> output_types,
	span<const numerical_type> input_types
) const noexcept
{
	return find_alternative(
		m_alternatives,
		[&] (const type_rule_descriptor &rule) noexcept
		{
			return resolve_alternative(
				rule,
				operation_data_types,
				output_types,
				input_types
			);
		}
	);
}

void type_rule_interpreter::throw_error(
	const operation_descriptor &descriptor,
	const type_rule_resolution &resolution
) const
{
	const auto &rule = m_alternatives[resolution.get_alternative()];
	const auto other_types = list_other_required_types(
		m_alternatives,
		resolution
	);
	throw_type_rule_error(
		descriptor,
		resolution,
		resolution.is_output_operand()
			? rule.get_output_slots()
			: rule.get_input_slots(),
		rule.get_pivots(),
		make_span(other_types)
	);
}

} // namespace rexlib
