// SPDX-License-Identifier: GPL-3.0-only

#include "fold_error.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace rexlib
{
namespace cuda
{

namespace
{

constexpr double infinity = std::numeric_limits<double>::infinity();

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

/// The smallest subnormal of the accumulator, twice what a rounding into
/// the subnormal range errs by at most: half of it is not a double.
double get_smallest_subnormal(numerical_type component_type) noexcept
{
	return component_type == numerical_type::float64 ?
		std::numeric_limits<double>::denorm_min() :
		static_cast<double>(std::numeric_limits<float>::denorm_min());
}

} // anonymous namespace

double get_unit_roundoff(numerical_type component_type) noexcept
{
	return component_type == numerical_type::float64 ?
		std::ldexp(1.0, -53) :
		std::ldexp(1.0, -24);
}

double measure_half_rounding(double reach)
{
	const double largest_half = 65504.0;
	return std::ldexp(std::min(reach, largest_half), -10) +
		std::ldexp(1.0, -24);
}

double measure_sum_modulus(const reduction_line &line, std::size_t part)
{
	const auto count = static_cast<double>(line.count);
	return std::abs(line.sums[part]) * (1.0 + count * std::ldexp(1.0, -52));
}

double measure_fold_error(
	numerical_type component_type,
	const reduction_line &line,
	std::size_t part,
	std::uint64_t roundings,
	std::uint64_t underflows
) noexcept
{
	if (
		line.are_whole[part] &&
		line.magnitudes[part] <= get_exact_whole_limit(component_type)
	)
	{
		return 0.0;
	}

	const auto rounding =
		static_cast<double>(roundings) * get_unit_roundoff(component_type);
	if (rounding >= 1.0)
	{
		return infinity;
	}
	const auto gamma = rounding / (1.0 - rounding);
	const auto count = static_cast<double>(line.count);
	const auto magnitude =
		line.magnitudes[part] * (1.0 + count * std::ldexp(1.0, -52));
	if (
		magnitude * (1.0 + gamma) >=
		get_largest_accumulator(component_type)
	)
	{
		return infinity;
	}

	return gamma * magnitude +
		static_cast<double>(underflows) *
			get_smallest_subnormal(component_type) * (1.0 + gamma);
}

double measure_fold_distance(
	numerical_type component_type,
	const reduction_line &line,
	std::size_t part,
	std::uint64_t roundings,
	std::uint64_t underflows
) noexcept
{
	const auto fold = measure_fold_error(
		component_type,
		line,
		part,
		roundings,
		underflows
	);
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

} // namespace cuda
} // namespace rexlib
