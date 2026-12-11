// SPDX-License-Identifier: GPL-3.0-only

#include "sum_tolerance.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

constexpr double infinity = std::numeric_limits<double>::infinity();

/// The unit roundoff of the accumulator of a floating point type.
double get_unit_roundoff(numerical_type component_type) noexcept
{
	return component_type == numerical_type::float64 ?
		std::ldexp(1.0, -53) :
		std::ldexp(1.0, -24);
}

/// The largest finite accumulator of a floating point type.
double get_largest_accumulator(numerical_type component_type) noexcept
{
	return component_type == numerical_type::float64 ?
		std::numeric_limits<double>::max() :
		static_cast<double>(std::numeric_limits<float>::max());
}

/// The largest whole number below which every whole number the accumulator
/// of a floating point type holds exactly.
double get_exact_whole_limit(numerical_type component_type) noexcept
{
	return component_type == numerical_type::float64 ?
		std::ldexp(1.0, 53) :
		std::ldexp(1.0, 24);
}

/// The distance of a part of the line.
/// The greatest distance of a fold of one part of a line from its exact
/// sum: 0 where no fold rounds, infinite where the order decides whether
/// it overflows, and otherwise γ(n−1)·M with the magnitude inflated by
/// its own rounding in double.
double measure_fold_error(
	numerical_type component_type,
	const reduction_line &line,
	std::size_t part
) noexcept
{
	if (
		line.are_whole[part] &&
		line.magnitudes[part] <= get_exact_whole_limit(component_type)
	)
	{
		return 0.0;
	}

	const auto count = static_cast<double>(line.count);
	const auto rounding = (count - 1.0) * get_unit_roundoff(component_type);
	if (rounding >= 1.0)
	{
		return infinity;
	}
	const auto gamma = rounding / (1.0 - rounding);
	const auto magnitude =
		line.magnitudes[part] * (1.0 + count * std::ldexp(1.0, -52));
	if (
		magnitude * (1.0 + gamma) >=
		get_largest_accumulator(component_type)
	)
	{
		return infinity;
	}

	return gamma * magnitude;
}

/// |S| of one part of a line, inflated by its own rounding in double.
double measure_sum_modulus(const reduction_line &line, std::size_t part)
{
	const auto count = static_cast<double>(line.count);
	return std::abs(line.sums[part]) * (1.0 + count * std::ldexp(1.0, -52));
}

/// The distance two roundings of values within a reach of one another
/// to half precision add: an epsilon of half precision of twice the
/// reach, or half the smallest subnormal each.
double measure_half_rounding(double reach)
{
	const double largest_half = 65504.0;
	return std::ldexp(std::min(reach, largest_half), -10) +
		std::ldexp(1.0, -24);
}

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

	const auto fold = measure_fold_error(component_type, line, part);
	if (fold == 0.0 || std::isinf(fold))
	{
		return fold;
	}
	if (component_type != numerical_type::float16)
	{
		return 2.0 * fold;
	}

	const double half_overflow = 65520.0;
	const auto sum = measure_sum_modulus(line, part);
	const auto reach = sum + fold;
	if (reach >= half_overflow)
	{
		return sum - fold >= half_overflow ? 0.0 : infinity;
	}

	return 2.0 * fold + measure_half_rounding(reach);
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
	const auto fold = measure_fold_error(component_type, line, part);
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
