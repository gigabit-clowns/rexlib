// SPDX-License-Identifier: GPL-3.0-only

#include "sum_tolerance.hpp"

#include "fold_error.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

double measure_sum_part_distance(
	numerical_type component_type,
	const reduction_line &line,
	std::size_t part
) noexcept
{
	// One addition at most, correctly rounded and the same on both sides.
	if (line.count <= 2)
	{
		return 0.0;
	}
	// Each term passes through every addition at most.
	return measure_fold_distance(
		component_type,
		line,
		part,
		line.count - 1,
		0
	);
}

double measure_mean_part_distance(
	numerical_type component_type,
	const reduction_line &line,
	std::size_t part
) noexcept
{
	// One addition and one division at most, each correctly rounded and
	// the same on both sides; a mean of nothing is a NaN on both.
	if (line.count <= 2)
	{
		return 0.0;
	}

	// An exact sum is divided the same way on both sides.
	const auto fold =
		measure_fold_error(component_type, line, part, line.count - 1, 0);
	if (fold == 0.0 || std::isinf(fold))
	{
		return fold;
	}

	// Each side's sum is within the fold of the exact one, and dividing it
	// moves it by at most the unit roundoff of the quotient.
	const auto count = static_cast<double>(line.count);
	const auto reach = (measure_sum_modulus(line, part) + fold) / count;
	const auto unit = get_unit_roundoff(component_type);
	const auto distance = 2.0 * (fold / count + unit * reach);
	if (component_type != numerical_type::float16)
	{
		return distance;
	}

	// A mean of half precision values stays within their range.
	return distance + measure_half_rounding(reach * (1.0 + unit));
}

/// The greatest distance of the parts of an element, each measured by a
/// function of its part.
template <typename Measure>
double measure_element_distance(
	numerical_type type,
	numerical_type component_type,
	const reduction_line &line,
	Measure measure_part
)
{
	const auto part_count = get_size(type) / get_size(component_type);
	double distance = 0.0;
	for (std::size_t part = 0; part < part_count; ++part)
	{
		distance = std::max(
			distance,
			measure_part(component_type, line, part)
		);
	}

	return distance;
}

/// The element type a mean of an element type gives: double for integers.
numerical_type get_mean_type(numerical_type type) noexcept
{
	const auto category = get_category(type);
	const bool is_inexact =
		category == numerical_type_category::floating_point ||
		category == numerical_type_category::complex;
	return is_inexact ? type : numerical_type::float64;
}

} // anonymous namespace

double measure_sum_distance(numerical_type type, const reduction_line &line)
{
	return measure_element_distance(
		type,
		make_real(type),
		line,
		measure_sum_part_distance
	);
}

double measure_mean_distance(numerical_type type, const reduction_line &line)
{
	const auto output_type = get_mean_type(type);
	return measure_element_distance(
		output_type,
		make_real(output_type),
		line,
		measure_mean_part_distance
	);
}

namespace
{

/// The tolerance of a reduction of a floating point or complex output,
/// a distance per element from the lines of its input.
tolerance make_line_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes,
	double (*measure)(numerical_type, const reduction_line&)
)
{
	return tolerance::make_within_distances(
		[type, measure, axes = std::move(axes)]
		(span<const const_array_ref> inputs)
		{
			const auto lines = measure_reduction_lines(
				inputs[0],
				make_span(axes)
			);
			std::vector<double> distances;
			distances.reserve(lines.size());
			for (const auto &line : lines)
			{
				distances.push_back(measure(type, line));
			}
			return distances;
		}
	);
}

} // anonymous namespace

tolerance make_sum_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes
)
{
	if (get_mean_type(type) != type)
	{
		return tolerance();
	}

	return make_line_tolerance(type, std::move(axes), measure_sum_distance);
}

tolerance make_mean_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes
)
{
	return make_line_tolerance(type, std::move(axes), measure_mean_distance);
}

} // namespace cuda
} // namespace rexlib
