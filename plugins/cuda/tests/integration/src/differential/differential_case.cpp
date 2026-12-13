// SPDX-License-Identifier: GPL-3.0-only

#include "differential_case.hpp"

#include <rexlib/core/operation/operation_arity.hpp>
#include <rexlib/core/operation/operation_descriptor.hpp>
#include <rexlib/core/operation/operation_signature.hpp>

#include <sstream>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

void write_operands(
	std::ostream &os,
	span<const operand_specification> operands
)
{
	for (std::size_t i = 0; i < operands.size(); ++i)
	{
		const auto &shape = operands[i].get_shape();
		os << (i == 0 ? "" : ", ") << operands[i].get_data_type() << " {";
		for (std::size_t axis = 0; axis < shape.size(); ++axis)
		{
			os << (axis == 0 ? "" : ", ") << shape[axis];
		}
		os << "}";
	}
}

} // anonymous namespace

differential_case::differential_case(
	std::shared_ptr<const operation> operation,
	std::vector<operand_specification> inputs,
	std::vector<value_domain> domains,
	std::vector<tolerance> tolerances
)
	: m_operation(std::move(operation))
	, m_inputs(std::move(inputs))
	, m_domains(std::move(domains))
	, m_preparations(m_inputs.size())
	, m_tolerances(std::move(tolerances))
	, m_outputs_deduced(true)
{
	if (!m_operation)
	{
		throw std::invalid_argument(
			"differential_case: Expected an operation."
		);
	}

	m_outputs.resize(
		m_operation->get_signature().get_arity().get_output_count()
	);
	check_counts();
	m_operation->get_signature().deduce(
		m_operation->get_descriptor(),
		make_span(m_outputs),
		make_span(m_inputs)
	);
	for (const auto &output : m_outputs)
	{
		if (output.get_data_type() == numerical_type::unknown)
		{
			throw std::invalid_argument(
				"differential_case: The operation does not deduce the type "
				"of every output: give the outputs."
			);
		}
	}
}

differential_case::differential_case(
	std::shared_ptr<const operation> operation,
	std::vector<operand_specification> outputs,
	std::vector<operand_specification> inputs,
	std::vector<value_domain> domains,
	std::vector<tolerance> tolerances
)
	: m_operation(std::move(operation))
	, m_outputs(std::move(outputs))
	, m_inputs(std::move(inputs))
	, m_domains(std::move(domains))
	, m_preparations(m_inputs.size())
	, m_tolerances(std::move(tolerances))
	, m_outputs_deduced(false)
{
	if (!m_operation)
	{
		throw std::invalid_argument(
			"differential_case: Expected an operation."
		);
	}

	check_counts();
	m_operation->get_signature().accept(
		m_operation->get_descriptor(),
		make_span(m_outputs),
		make_span(m_inputs)
	);
}

const operation& differential_case::get_operation() const noexcept
{
	return *m_operation;
}

span<const operand_specification>
differential_case::get_outputs() const noexcept
{
	return make_span(m_outputs);
}

span<const operand_specification>
differential_case::get_inputs() const noexcept
{
	return make_span(m_inputs);
}

span<const value_domain> differential_case::get_domains() const noexcept
{
	return make_span(m_domains);
}

void differential_case::set_preparation(
	std::size_t input,
	input_preparation preparation
)
{
	m_preparations.at(input) = std::move(preparation);
}

const input_preparation& differential_case::get_preparation(
	std::size_t input
) const
{
	return m_preparations.at(input);
}

span<const tolerance> differential_case::get_tolerances() const noexcept
{
	return make_span(m_tolerances);
}

bool differential_case::are_outputs_deduced() const noexcept
{
	return m_outputs_deduced;
}

std::string differential_case::describe() const
{
	std::ostringstream result;
	result << m_operation->get_descriptor() << ": ";
	write_operands(result, make_span(m_inputs));
	result << " -> ";
	write_operands(result, make_span(m_outputs));
	return result.str();
}

void differential_case::check_counts() const
{
	const auto arity = m_operation->get_signature().get_arity();
	if (
		m_outputs.size() != arity.get_output_count() ||
		m_inputs.size() != arity.get_input_count() ||
		m_domains.size() != m_inputs.size() ||
		m_tolerances.size() != m_outputs.size()
	)
	{
		throw std::invalid_argument(
			"differential_case: Expected as many outputs and tolerances, and "
			"inputs and domains, as the operation has operands."
		);
	}
}

} // namespace cuda
} // namespace rexlib
