// SPDX-License-Identifier: GPL-3.0-only

#include "vecdot_tolerance.hpp"

#include "fold_error.hpp"

#include <algorithm>
#include <vector>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The greatest distance of one part of two contractions of a line.
double measure_vecdot_part_distance(
	numerical_type component_type,
	bool is_complex,
	const reduction_line &line,
	std::size_t part
) noexcept
{
	const auto count = line.count;
	if (count == 0)
	{
		return 0.0;
	}

	if (component_type == numerical_type::float16)
	{
		// The products are exact in the single precision accumulator.
		return measure_fold_distance(
			component_type,
			line,
			part,
			is_complex ? count : count - 1,
			0
		);
	}

	return measure_fold_distance(
		component_type,
		line,
		part,
		is_complex ? count + 1 : count,
		is_complex ? 3 * count : count
	);
}

bool is_inexact(numerical_type type) noexcept
{
	const auto category = get_category(type);
	return category == numerical_type_category::floating_point ||
		category == numerical_type_category::complex;
}

} // anonymous namespace

double measure_vecdot_distance(
	numerical_type type,
	const reduction_line &line
)
{
	const auto component_type = make_real(type);
	const auto part_count = get_size(type) / get_size(component_type);
	double distance = 0.0;
	for (std::size_t part = 0; part < part_count; ++part)
	{
		distance = std::max(
			distance,
			measure_vecdot_part_distance(
				component_type,
				part_count == 2,
				line,
				part
			)
		);
	}
	return distance;
}

tolerance make_vecdot_tolerance(numerical_type type, std::size_t axis)
{
	if (!is_inexact(type))
	{
		return tolerance();
	}

	return tolerance::make_within_distances(
		[type, axis] (span<const const_array_ref> inputs)
		{
			const auto lines =
				measure_vecdot_lines(inputs[0], inputs[1], axis);
			std::vector<double> distances;
			distances.reserve(lines.size());
			for (const auto &line : lines)
			{
				distances.push_back(measure_vecdot_distance(type, line));
			}
			return distances;
		}
	);
}

} // namespace cuda
} // namespace rexlib
