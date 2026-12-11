// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_subject.hpp"

#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation_signature.hpp>
#include <rexlib/core/span.hpp>

#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

reduction_subject::reduction_subject(
	operation_maker make_operation,
	tolerance_maker make_tolerance,
	std::size_t admitted_type_count
)
	: m_make_operation(std::move(make_operation))
	, m_make_tolerance(std::move(make_tolerance))
	, m_admitted_type_count(admitted_type_count)
{
	if (!m_make_operation || !m_make_tolerance)
	{
		throw std::invalid_argument(
			"reduction_subject: Expected a maker of the operation and one "
			"of the tolerance."
		);
	}
}

std::string reduction_subject::get_name() const
{
	return m_make_operation(ops::axis_list{ 0 }, false)
		->get_descriptor()
		.get_name();
}

std::size_t reduction_subject::get_admitted_type_count() const noexcept
{
	return m_admitted_type_count;
}

std::vector<numerical_type> reduction_subject::list_admitted_types() const
{
	const auto operation = m_make_operation(ops::axis_list{ 0 }, false);
	std::vector<numerical_type> result;
	for (std::size_t value = 0;
		value < static_cast<std::size_t>(numerical_type::count); ++value)
	{
		const auto type = static_cast<numerical_type>(value);
		std::vector<operand_specification> outputs(1);
		std::vector<operand_specification> inputs = {
			operand_specification({ 2 }, type),
		};
		try
		{
			operation->get_signature().deduce(
				operation->get_descriptor(),
				make_span(outputs),
				make_span(inputs)
			);
		}
		catch (const std::invalid_argument&)
		{
			continue;
		}
		result.push_back(type);
	}

	return result;
}

differential_case reduction_subject::make_case(
	numerical_type type,
	std::vector<std::size_t> extents,
	ops::axis_list axes,
	bool keep_dimensions,
	const value_domain &domain
) const
{
	auto bound = m_make_tolerance(type, axes);
	return differential_case(
		m_make_operation(std::move(axes), keep_dimensions),
		{ operand_specification(std::move(extents), type) },
		{ domain },
		{ std::move(bound) }
	);
}

} // namespace cuda
} // namespace rexlib
