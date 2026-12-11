// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_lines.hpp"

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <cmath>
#include <cstring>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

template <typename T>
T read_value(const unsigned char *data) noexcept
{
	T value{};
	std::memcpy(&value, data, sizeof(T));
	return value;
}

/// The value of a component of a floating point type.
double read_component(numerical_type type, const unsigned char *data)
{
	switch (type)
	{
	case numerical_type::float16:
		return static_cast<float>(read_value<float16_t>(data));
	case numerical_type::float32:
		return read_value<float>(data);
	case numerical_type::float64:
		return read_value<double>(data);
	default:
		throw std::invalid_argument(
			"measure_reduction_lines: Expected a floating point or complex "
			"array."
		);
	}
}

void add_component(reduction_line &line, std::size_t part, double value)
{
	if (!std::isfinite(value))
	{
		line.have_non_finite[part] = true;
		return;
	}

	line.magnitudes[part] += std::abs(value);
	line.sums[part] += value;
	line.are_whole[part] = line.are_whole[part] && value == std::floor(value);
}

} // anonymous namespace

std::vector<reduction_line> measure_reduction_lines(
	const_array_ref input,
	span<const std::size_t> axes
)
{
	const auto &descriptor = input.get_descriptor();
	const auto type = descriptor.get_data_type();
	const auto component_type = make_real(type);
	const auto component_size = get_size(component_type);
	const auto part_count = get_size(type) / component_size;

	const auto &layout = descriptor.get_layout();
	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	layout.get_extents(extents);
	layout.get_strides(strides);
	const auto rank = extents.size();

	std::vector<bool> is_reduced(rank, false);
	for (const auto axis : axes)
	{
		if (axis >= rank)
		{
			throw std::invalid_argument(
				"measure_reduction_lines: Expected axes below the rank."
			);
		}
		is_reduced[axis] = true;
	}

	// The step in the output of a step along each axis: row-major over the
	// kept axes, none along a reduced one.
	std::vector<std::size_t> output_steps(rank, 0);
	std::size_t line_count = 1;
	for (std::size_t axis = rank; axis-- > 0;)
	{
		if (!is_reduced[axis])
		{
			output_steps[axis] = line_count;
			line_count *= extents[axis];
		}
	}

	const auto element_count = layout.compute_element_count();
	std::vector<reduction_line> lines(line_count);
	if (element_count == 0)
	{
		return lines;
	}

	const auto *const base = static_cast<const unsigned char*>(
		get_host_data(input)
	);
	const auto element_size = get_size(type);
	std::vector<std::size_t> index(rank, 0);
	std::ptrdiff_t offset = layout.get_offset();
	std::size_t line = 0;
	for (std::size_t element = 0; element < element_count; ++element)
	{
		auto &current = lines[line];
		++current.count;
		const auto *const data =
			base + offset * static_cast<std::ptrdiff_t>(element_size);
		for (std::size_t part = 0; part < part_count; ++part)
		{
			add_component(
				current,
				part,
				read_component(component_type, data + part * component_size)
			);
		}

		// Step the index in row-major order.
		for (std::size_t axis = rank; axis-- > 0;)
		{
			++index[axis];
			offset += strides[axis];
			line += output_steps[axis];
			if (index[axis] < extents[axis])
			{
				break;
			}
			offset -= strides[axis] * static_cast<std::ptrdiff_t>(index[axis]);
			line -= output_steps[axis] * index[axis];
			index[axis] = 0;
		}
	}

	return lines;
}

} // namespace cuda
} // namespace rexlib
