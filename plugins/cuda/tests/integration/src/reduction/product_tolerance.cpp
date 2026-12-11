// SPDX-License-Identifier: GPL-3.0-only

#include "product_tolerance.hpp"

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

/// The limits of an accumulator, as base-2 exponents.
struct accumulator_limits
{
	double unit_roundoff;
	double log2_largest;
	double log2_smallest_normal;
	double smallest_subnormal;
};

accumulator_limits get_limits(numerical_type component_type) noexcept
{
	if (component_type == numerical_type::float64)
	{
		return {
			std::ldexp(1.0, -53),
			1024.0,
			-1022.0,
			std::ldexp(1.0, -1074)
		};
	}

	return { std::ldexp(1.0, -24), 128.0, -126.0, std::ldexp(1.0, -149) };
}

} // anonymous namespace

double measure_product_distance(numerical_type type, const product_line &line)
{
	const auto component_type = make_real(type);
	const bool is_complex = get_size(type) != get_size(component_type);
	if (line.count <= 1 || (!is_complex && line.count <= 2))
	{
		return 0.0;
	}

	const auto limits = get_limits(component_type);
	const auto multiplications = static_cast<double>(line.count - 1);
	const auto rounding = multiplications * limits.unit_roundoff *
		(is_complex ? std::sqrt(5.0) : 1.0);
	if (rounding >= 0.5)
	{
		return infinity;
	}
	// γ(n−1) for real factors; (1 + √5·u)^(n−1) − 1 for complex ones,
	// which γ of √5·(n−1)·u bounds.
	const auto growth = rounding / (1.0 - rounding);

	// Every partial product, in any order, stays normal.
	const bool is_in_range =
		line.log2_largest + std::log2(1.0 + growth) < limits.log2_largest &&
		line.log2_smallest + std::log2(1.0 - growth) >=
			limits.log2_smallest_normal;
	if (!is_in_range)
	{
		return infinity;
	}

	if (!is_complex && (line.has_zero || line.has_non_finite))
	{
		return 0.0;
	}

	const auto modulus = line.has_zero ? 0.0 : std::exp2(line.log2_modulus);
	auto distance = 2.0 * growth * modulus;
	if (is_complex)
	{
		distance += 4.0 * multiplications * limits.smallest_subnormal *
			std::max(1.0, std::exp2(line.log2_largest));
	}
	if (component_type != numerical_type::float16)
	{
		return distance;
	}

	const double largest_half = 65504.0;
	const double half_overflow = 65520.0;
	const auto reach = modulus * (1.0 + growth);
	if (reach >= half_overflow)
	{
		// A real product beyond the range is an infinity on both sides; a
		// complex one may leave it in either part, or not.
		return !is_complex && modulus * (1.0 - growth) >= half_overflow
			? 0.0
			: infinity;
	}

	return distance + std::ldexp(std::min(reach, largest_half), -10) +
		std::ldexp(1.0, -24);
}

tolerance make_product_tolerance(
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
			const auto lines = measure_product_lines(
				inputs[0],
				make_span(axes)
			);
			std::vector<double> distances;
			distances.reserve(lines.size());
			for (const auto &line : lines)
			{
				distances.push_back(measure_product_distance(type, line));
			}
			return distances;
		}
	);
}

} // namespace cuda
} // namespace rexlib
