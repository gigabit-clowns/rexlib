// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_subject.hpp"

#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation_signature.hpp>
#include <rexlib/core/span.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The drawer's own domain for the type.
value_domain make_automatic(numerical_type /*type*/)
{
	return value_domain();
}

/// Whole numbers whose partial sums along a line stay whole numbers no
/// larger than 2^24, which every accumulator holds exactly.
std::optional<value_domain> make_bounded_whole_numbers(
	numerical_type /*type*/,
	std::uint64_t reduced
)
{
	const auto bound = std::floor(
		std::ldexp(1.0, 24) /
		static_cast<double>(std::max<std::uint64_t>(reduced, 1))
	);
	return value_domain::make_whole_numbers(-bound, bound);
}

} // anonymous namespace

reduction_subject::reduction_subject(
	operation_maker make_operation,
	tolerance_maker make_tolerance,
	std::size_t admitted_type_count
)
	: m_make_operation(std::move(make_operation))
	, m_make_tolerance(std::move(make_tolerance))
	, m_admitted_type_count(admitted_type_count)
	, m_make_domain(make_automatic)
	, m_make_large_domain(make_bounded_whole_numbers)
	, m_admits_empty_axes(true)
	, m_keeps_axes(true)
	, m_takes_one_axis(false)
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

reduction_subject reduction_subject::without_empty_axes() const
{
	auto result = *this;
	result.m_admits_empty_axes = false;
	return result;
}

bool reduction_subject::admits_empty_axes() const noexcept
{
	return m_admits_empty_axes;
}

reduction_subject reduction_subject::without_kept_axes() const
{
	auto result = *this;
	result.m_keeps_axes = false;
	return result;
}

bool reduction_subject::keeps_axes() const noexcept
{
	return m_keeps_axes;
}

reduction_subject reduction_subject::along_one_axis() const
{
	auto result = *this;
	result.m_takes_one_axis = true;
	return result;
}

bool reduction_subject::takes_one_axis() const noexcept
{
	return m_takes_one_axis;
}

reduction_subject reduction_subject::with_domain(
	domain_maker make_domain
) const
{
	if (!make_domain)
	{
		throw std::invalid_argument(
			"reduction_subject::with_domain: Expected a maker of the domain."
		);
	}

	auto result = *this;
	result.m_make_domain = std::move(make_domain);
	return result;
}

value_domain reduction_subject::make_domain(numerical_type type) const
{
	return m_make_domain(type);
}

reduction_subject reduction_subject::with_large_domain(
	large_domain_maker make_large_domain
) const
{
	if (!make_large_domain)
	{
		throw std::invalid_argument(
			"reduction_subject::with_large_domain: Expected a maker of the "
			"domain."
		);
	}

	auto result = *this;
	result.m_make_large_domain = std::move(make_large_domain);
	return result;
}

std::optional<value_domain> reduction_subject::make_large_domain(
	numerical_type type,
	std::uint64_t reduced
) const
{
	return m_make_large_domain(type, reduced);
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
