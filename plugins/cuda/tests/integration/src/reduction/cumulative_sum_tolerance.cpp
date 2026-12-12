// SPDX-License-Identifier: GPL-3.0-only

#include "cumulative_sum_tolerance.hpp"

#include "fold_error.hpp"

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

constexpr double infinity = std::numeric_limits<double>::infinity();

/// The largest whole number below which every partial sum of whole half
/// precision values is a half precision value.
constexpr double half_exact_whole_limit = 2048.0;

/// The smallest value that rounds to an infinity in half precision.
constexpr double half_overflow = 65520.0;

double measure_half_part_distance(
	const reduction_line &prefix,
	std::size_t part,
	double sequential
) noexcept
{
	if (
		prefix.count <= 2 ||
		(
			prefix.are_whole[part] &&
			prefix.magnitudes[part] <= half_exact_whole_limit
		)
	)
	{
		return 0.0;
	}
	if (!std::isfinite(sequential))
	{
		return infinity;
	}

	const auto fold = measure_fold_error(
		numerical_type::float16,
		prefix,
		part,
		prefix.count - 1,
		0
	);
	const auto reach = measure_sum_modulus(prefix, part) + fold;
	if (std::isinf(fold) || reach >= half_overflow)
	{
		return infinity;
	}

	const auto count = static_cast<double>(prefix.count);
	const auto exact_rounding =
		prefix.magnitudes[part] * count * std::ldexp(1.0, -52);
	const auto sequential_distance =
		std::abs(sequential - prefix.sums[part]) + exact_rounding;
	return sequential_distance + fold + measure_half_rounding(reach) / 2.0;
}

double measure_part_distance(
	numerical_type component_type,
	const reduction_line &prefix,
	std::size_t part,
	double sequential
) noexcept
{
	if (component_type == numerical_type::float16)
	{
		return measure_half_part_distance(prefix, part, sequential);
	}
	if (prefix.count <= 2)
	{
		return 0.0;
	}
	return measure_fold_distance(
		component_type,
		prefix,
		part,
		prefix.count - 1,
		0
	);
}

} // anonymous namespace

double add_in_half(double sum, double value) noexcept
{
	const auto single = static_cast<float>(sum) + static_cast<float>(value);
	return static_cast<float>(float16_t(single));
}

double measure_cumulative_sum_distance(
	numerical_type type,
	const reduction_line &prefix,
	const std::array<double, 2> &sequential
)
{
	const auto component_type = make_real(type);
	const auto part_count = get_size(type) / get_size(component_type);
	double distance = 0.0;
	for (std::size_t part = 0; part < part_count; ++part)
	{
		distance = std::max(
			distance,
			measure_part_distance(
				component_type,
				prefix,
				part,
				sequential[part]
			)
		);
	}

	return distance;
}

tolerance make_cumulative_sum_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes
)
{
	if (axes.size() != 1)
	{
		throw std::invalid_argument(
			"make_cumulative_sum_tolerance: Expected one axis."
		);
	}

	const auto category = get_category(type);
	if (
		category != numerical_type_category::floating_point &&
		category != numerical_type_category::complex
	)
	{
		return tolerance();
	}

	const auto axis = axes.front();
	return tolerance::make_within_distances(
		[type, axis] (span<const const_array_ref> inputs)
		{
			const bool is_half = make_real(type) == numerical_type::float16;
			std::vector<std::array<double, 2>> sequentials;
			std::vector<double> distances;
			distances.reserve(
				inputs[0].get_descriptor().get_layout().compute_element_count()
			);
			walk_prefix_lines(
				inputs[0],
				axis,
				[&] (
					std::size_t line,
					const reduction_line &prefix,
					const std::array<double, 2> &components
				)
				{
					if (line >= sequentials.size())
					{
						sequentials.resize(line + 1);
					}
					auto &sequential = sequentials[line];
					for (std::size_t part = 0; is_half && part < 2; ++part)
					{
						if (std::isfinite(components[part]))
						{
							sequential[part] =
								add_in_half(sequential[part], components[part]);
						}
					}
					distances.push_back(
						measure_cumulative_sum_distance(type, prefix, sequential)
					);
				}
			);
			return distances;
		}
	);
}

} // namespace cuda
} // namespace rexlib
