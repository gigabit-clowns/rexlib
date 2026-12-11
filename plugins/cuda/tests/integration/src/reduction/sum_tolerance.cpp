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
double measure_part_distance(
	numerical_type component_type,
	const reduction_line &line,
	std::size_t part
) noexcept
{
	// The magnitude and the sum were added in double: each is within
	// count·2^-53 of its own value, which the factor covers.
	const auto count = static_cast<double>(line.count);
	const auto slack = 1.0 + count * std::ldexp(1.0, -52);
	const auto magnitude = line.magnitudes[part] * slack;
	const auto sum = std::abs(line.sums[part]) * slack;

	if (line.count <= 1)
	{
		return 0.0;
	}
	// Whole numbers add exactly in double up to 2^53, past every limit.
	if (
		line.are_whole[part] &&
		line.magnitudes[part] <= get_exact_whole_limit(component_type)
	)
	{
		return 0.0;
	}

	const auto rounding =
		(count - 1.0) * get_unit_roundoff(component_type);
	if (rounding >= 1.0)
	{
		return infinity;
	}
	// A partial sum is within its own error of a sum of moduli no larger
	// than the magnitude, so it stays below (1 + γ) times it.
	const auto gamma = rounding / (1.0 - rounding);
	if (
		magnitude * (1.0 + gamma) >=
		get_largest_accumulator(component_type)
	)
	{
		return infinity;
	}
	const auto fold = gamma * magnitude;
	if (component_type != numerical_type::float16)
	{
		return 2.0 * fold;
	}

	// Each side rounds a float within fold of the exact sum to half
	// precision, moving it by at most half a unit in the last place there:
	// 2^-11 of its modulus, or 2^-25 below the normal range.
	const double largest_half = 65504.0;
	const double half_overflow = 65520.0;
	const auto reach = sum + fold;
	if (reach >= half_overflow)
	{
		return sum - fold >= half_overflow ? 0.0 : infinity;
	}

	return 2.0 * fold +
		std::ldexp(std::min(reach, largest_half), -10) +
		std::ldexp(1.0, -24);
}

} // anonymous namespace

double measure_sum_distance(numerical_type type, const reduction_line &line)
{
	const auto component_type = make_real(type);
	const auto part_count = get_size(type) / get_size(component_type);
	double distance = 0.0;
	for (std::size_t part = 0; part < part_count; ++part)
	{
		distance = std::max(
			distance,
			measure_part_distance(component_type, line, part)
		);
	}

	return distance;
}

tolerance make_sum_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes
)
{
	const auto category = get_category(type);
	const bool is_floating =
		category == numerical_type_category::floating_point ||
		category == numerical_type_category::complex;
	if (!is_floating)
	{
		return tolerance();
	}

	return tolerance::make_within_distances(
		[type, axes = std::move(axes)] (span<const const_array_ref> inputs)
		{
			const auto lines = measure_reduction_lines(
				inputs[0],
				make_span(axes)
			);
			std::vector<double> distances;
			distances.reserve(lines.size());
			for (const auto &line : lines)
			{
				distances.push_back(measure_sum_distance(type, line));
			}
			return distances;
		}
	);
}

} // namespace cuda
} // namespace rexlib
