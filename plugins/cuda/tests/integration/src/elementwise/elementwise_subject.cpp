// SPDX-License-Identifier: GPL-3.0-only

#include "elementwise_subject.hpp"

#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation_arity.hpp>
#include <rexlib/core/operation/operation_descriptor.hpp>
#include <rexlib/core/operation/operation_signature.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

constexpr auto type_count = static_cast<std::size_t>(numerical_type::count);

} // anonymous namespace

elementwise_subject::elementwise_subject(
	std::shared_ptr<const operation> operation,
	std::size_t admitted_type_count,
	domain_sets_maker make_domain_sets,
	tolerances_maker make_tolerances
)
	: elementwise_subject(
		std::move(operation),
		admitted_type_count,
		input_types_maker(),
		std::move(make_domain_sets),
		std::move(make_tolerances)
	)
{
}

elementwise_subject::elementwise_subject(
	std::shared_ptr<const operation> operation,
	std::size_t admitted_type_count,
	input_types_maker make_input_types,
	domain_sets_maker make_domain_sets,
	tolerances_maker make_tolerances
)
	: m_operation(std::move(operation))
	, m_admitted_type_count(admitted_type_count)
	, m_make_input_types(std::move(make_input_types))
	, m_make_domain_sets(std::move(make_domain_sets))
	, m_make_tolerances(std::move(make_tolerances))
{
	if (!m_operation)
	{
		throw std::invalid_argument(
			"elementwise_subject: The operation is null."
		);
	}
	if (!m_make_domain_sets || !m_make_tolerances)
	{
		throw std::invalid_argument("elementwise_subject: A maker is empty.");
	}
}

const std::shared_ptr<const operation>&
elementwise_subject::get_operation() const noexcept
{
	return m_operation;
}

std::string elementwise_subject::get_name() const
{
	return std::string(m_operation->get_descriptor().get_name());
}

std::size_t elementwise_subject::get_input_count() const
{
	return m_operation->get_signature().get_arity().get_input_count();
}

std::size_t elementwise_subject::get_admitted_type_count() const noexcept
{
	return m_admitted_type_count;
}

bool elementwise_subject::admits(numerical_type type) const
{
	const auto arity = m_operation->get_signature().get_arity();
	std::vector<operand_specification> outputs(arity.get_output_count());
	std::vector<operand_specification> inputs;
	for (const auto input_type : make_input_types(type))
	{
		inputs.emplace_back(shape_type(), input_type);
	}
	try
	{
		m_operation->get_signature().deduce(
			m_operation->get_descriptor(),
			make_span(outputs),
			make_span(inputs)
		);
	}
	catch (const std::invalid_argument&)
	{
		return false;
	}

	return true;
}

std::vector<numerical_type> elementwise_subject::list_admitted_types() const
{
	std::vector<numerical_type> result;
	for (std::size_t type = 0; type < type_count; ++type)
	{
		if (admits(static_cast<numerical_type>(type)))
		{
			result.push_back(static_cast<numerical_type>(type));
		}
	}

	return result;
}

std::vector<numerical_type> elementwise_subject::list_sampled_types() const
{
	std::vector<numerical_type> result;
	for (const auto type : {
		numerical_type::uint8,
		numerical_type::float16,
		numerical_type::int32,
		numerical_type::float64,
		numerical_type::complex_float64,
	})
	{
		if (admits(type))
		{
			result.push_back(type);
		}
	}

	return result.empty() ? list_admitted_types() : result;
}

std::vector<elementwise_input_kind> elementwise_subject::list_input_kinds(
	span<const numerical_type> types
) const
{
	std::vector<elementwise_input_kind> result;
	for (const auto type : types)
	{
		if (!admits(type))
		{
			continue;
		}

		for (auto &domains : m_make_domain_sets(type))
		{
			result.push_back(
				{ type, make_input_types(type), std::move(domains) }
			);
		}
	}

	return result;
}

differential_case elementwise_subject::make_case(
	const elementwise_input_kind &kind,
	const std::vector<shape_type> &shapes
) const
{
	if (shapes.size() != kind.input_types.size())
	{
		throw std::invalid_argument(
			"elementwise_subject::make_case: The count of shapes is not that "
			"of the inputs."
		);
	}

	std::vector<operand_specification> inputs;
	for (std::size_t i = 0; i < shapes.size(); ++i)
	{
		inputs.emplace_back(shapes[i], kind.input_types[i]);
	}

	return differential_case(
		m_operation,
		std::move(inputs),
		kind.domains,
		m_make_tolerances(kind.type)
	);
}

differential_case elementwise_subject::make_case(
	const elementwise_input_kind &kind,
	const shape_type &shape
) const
{
	return make_case(
		kind,
		std::vector<shape_type>(kind.input_types.size(), shape)
	);
}

std::vector<tolerance>
elementwise_subject::make_tolerances(numerical_type type) const
{
	return m_make_tolerances(type);
}

elementwise_subject elementwise_subject::except_notable_values_of(
	std::vector<numerical_type> types
) const
{
	for (const auto type : types)
	{
		if (!admits(type))
		{
			throw std::invalid_argument(
				"elementwise_subject::except_notable_values_of: The type "
				"rule does not admit a type."
			);
		}
	}

	auto result = *this;
	result.m_excepted_notable_types = std::move(types);
	return result;
}

bool elementwise_subject::excepts_notable_values_of(
	numerical_type type
) const noexcept
{
	return std::find(
		m_excepted_notable_types.cbegin(),
		m_excepted_notable_types.cend(),
		type
	) != m_excepted_notable_types.cend();
}

elementwise_subject::domain_sets_maker
elementwise_subject::anywhere(std::size_t input_count)
{
	return [input_count] (numerical_type)
	{
		return std::vector<domain_set>{ domain_set(input_count) };
	};
}

elementwise_subject::tolerances_maker
elementwise_subject::exactly(std::size_t output_count)
{
	return [output_count] (numerical_type)
	{
		return std::vector<tolerance>(output_count);
	};
}

std::vector<numerical_type>
elementwise_subject::make_input_types(numerical_type type) const
{
	if (m_make_input_types)
	{
		return m_make_input_types(type);
	}

	return std::vector<numerical_type>(get_input_count(), type);
}

} // namespace cuda
} // namespace rexlib
