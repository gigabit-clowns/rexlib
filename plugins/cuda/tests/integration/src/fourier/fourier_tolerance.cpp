// SPDX-License-Identifier: GPL-3.0-only

#include "fourier_tolerance.hpp"

#include "../reduction/fold_error.hpp"
#include "../reduction/reduction_lines.hpp"

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>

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

/// The smallest positive value of a real floating point type.
double get_smallest_subnormal(numerical_type component_type) noexcept
{
	return component_type == numerical_type::float32
		? static_cast<double>(std::numeric_limits<float>::denorm_min())
		: std::numeric_limits<double>::denorm_min();
}

/// The levels of a transform along axes of these extents.
double count_levels(span<const std::size_t> extents) noexcept
{
	double levels = 0.0;
	for (const auto extent : extents)
	{
		if (extent > 1)
		{
			levels += std::ceil(std::log2(static_cast<double>(extent))) + 2.0;
		}
	}
	return levels;
}

/// The line of the input each element of the output is a transform of,
/// in row-major order over both: row-major over the axes not transformed.
std::vector<std::size_t> map_elements_to_lines(
	const std::vector<std::size_t> &extents,
	const std::vector<bool> &is_transformed
)
{
	const auto rank = extents.size();
	std::vector<std::size_t> steps(rank, 0);
	std::size_t line_count = 1;
	std::size_t element_count = 1;
	for (std::size_t axis = rank; axis-- > 0;)
	{
		if (!is_transformed[axis])
		{
			steps[axis] = line_count;
			line_count *= extents[axis];
		}
		element_count *= extents[axis];
	}

	std::vector<std::size_t> result;
	result.reserve(element_count);
	std::vector<std::size_t> index(rank, 0);
	std::size_t line = 0;
	for (std::size_t element = 0; element < element_count; ++element)
	{
		result.push_back(line);
		for (std::size_t axis = rank; axis-- > 0;)
		{
			++index[axis];
			line += steps[axis];
			if (index[axis] < extents[axis])
			{
				break;
			}
			line -= steps[axis] * index[axis];
			index[axis] = 0;
		}
	}
	return result;
}

/// The distance of two transforms of a line, with levels on top of those
/// of a complex transform.
double measure_distance(
	numerical_type type,
	span<const std::size_t> extents,
	double square_sum,
	double scale,
	double extra_levels
)
{
	if (get_category(type) != numerical_type_category::complex)
	{
		throw std::invalid_argument(
			"measure_fourier_distance: Expected a complex type."
		);
	}

	const auto component_type = make_real(type);
	double sample_count = 1.0;
	for (const auto extent : extents)
	{
		sample_count *= static_cast<double>(extent);
	}

	const auto levels = count_levels(extents) + extra_levels;
	const auto side = (fourier_level_error * levels + 1.0) *
		get_unit_roundoff(component_type) *
		std::sqrt(sample_count * square_sum) * scale;
	return 2.0 * side + get_smallest_subnormal(component_type);
}

} // anonymous namespace

double measure_fourier_distance(
	numerical_type type,
	span<const std::size_t> extents,
	double square_sum,
	double scale
)
{
	return measure_distance(type, extents, square_sum, scale, 0.0);
}

double measure_real_fourier_distance(
	numerical_type type,
	span<const std::size_t> extents,
	double square_sum,
	double scale
)
{
	return measure_distance(
		type,
		extents,
		square_sum,
		scale,
		fourier_real_levels
	);
}

tolerance make_fourier_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes,
	ops::fourier_normalization normalization,
	ops::fourier_direction direction
)
{
	if (get_category(type) != numerical_type_category::complex)
	{
		throw std::invalid_argument(
			"make_fourier_tolerance: Expected a complex type."
		);
	}

	return tolerance::make_within_distances(
		[type, normalization, direction, axes = std::move(axes)]
		(span<const const_array_ref> inputs)
		{
			std::vector<std::size_t> extents;
			inputs[0].get_descriptor().get_layout().get_extents(extents);
			std::vector<bool> is_transformed(extents.size(), false);
			std::vector<std::size_t> transformed;
			std::size_t sample_count = 1;
			for (const auto axis : axes)
			{
				is_transformed.at(axis) = true;
				transformed.push_back(extents[axis]);
				sample_count *= extents[axis];
			}

			const auto scale = ops::get_fourier_scale(
				normalization,
				direction,
				sample_count
			);
			const auto lines = measure_reduction_lines(
				inputs[0],
				make_span(axes)
			);
			std::vector<double> line_distances;
			line_distances.reserve(lines.size());
			for (const auto &line : lines)
			{
				line_distances.push_back(measure_fourier_distance(
					type,
					make_span(transformed),
					line.squares[0] + line.squares[1],
					scale
				));
			}

			const auto element_lines =
				map_elements_to_lines(extents, is_transformed);
			std::vector<double> distances;
			distances.reserve(element_lines.size());
			for (const auto line : element_lines)
			{
				distances.push_back(line_distances[line]);
			}
			return distances;
		}
	);
}

tolerance make_real_fourier_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes,
	std::size_t extent,
	ops::fourier_normalization normalization,
	ops::fourier_direction direction
)
{
	if (get_category(type) != numerical_type_category::complex)
	{
		throw std::invalid_argument(
			"make_real_fourier_tolerance: Expected a complex type."
		);
	}
	if (axes.empty())
	{
		throw std::invalid_argument(
			"make_real_fourier_tolerance: Expected the halved axis."
		);
	}

	return tolerance::make_within_distances(
		[type, extent, normalization, direction, axes = std::move(axes)]
		(span<const const_array_ref> inputs)
		{
			const bool forward = direction == ops::fourier_direction::forward;
			const auto halved = axes.back();
			std::vector<std::size_t> signal;
			inputs[0].get_descriptor().get_layout().get_extents(signal);
			auto output = signal;
			signal.at(halved) = extent;
			output[halved] = forward ? extent / 2 + 1 : extent;

			std::vector<bool> is_transformed(signal.size(), false);
			std::vector<std::size_t> transformed;
			std::size_t sample_count = 1;
			for (const auto axis : axes)
			{
				is_transformed.at(axis) = true;
				transformed.push_back(signal[axis]);
				sample_count *= signal[axis];
			}

			const auto scale = ops::get_fourier_scale(
				normalization,
				direction,
				sample_count
			);
			const double weight = forward ? 1.0 : 2.0;
			const auto lines = measure_reduction_lines(
				inputs[0],
				make_span(axes)
			);
			std::vector<double> line_distances;
			line_distances.reserve(lines.size());
			for (const auto &line : lines)
			{
				line_distances.push_back(measure_real_fourier_distance(
					type,
					make_span(transformed),
					weight * (line.squares[0] + line.squares[1]),
					scale
				));
			}

			const auto element_lines =
				map_elements_to_lines(output, is_transformed);
			std::vector<double> distances;
			distances.reserve(element_lines.size());
			for (const auto line : element_lines)
			{
				distances.push_back(line_distances[line]);
			}
			return distances;
		}
	);
}

} // namespace cuda
} // namespace rexlib
