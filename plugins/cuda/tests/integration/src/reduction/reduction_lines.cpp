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

/// A component as the double a backend lifts it to: integers convert, as
/// a mean converts them to its double accumulator.
double read_component(numerical_type type, const unsigned char *data)
{
	switch (type)
	{
	case numerical_type::boolean:
		return read_value<bool>(data) ? 1.0 : 0.0;
	case numerical_type::int8:
		return read_value<std::int8_t>(data);
	case numerical_type::uint8:
		return read_value<std::uint8_t>(data);
	case numerical_type::int16:
		return read_value<std::int16_t>(data);
	case numerical_type::uint16:
		return read_value<std::uint16_t>(data);
	case numerical_type::int32:
		return read_value<std::int32_t>(data);
	case numerical_type::uint32:
		return read_value<std::uint32_t>(data);
	case numerical_type::int64:
		return static_cast<double>(read_value<std::int64_t>(data));
	case numerical_type::uint64:
		return static_cast<double>(read_value<std::uint64_t>(data));
	case numerical_type::float16:
		return static_cast<float>(read_value<float16_t>(data));
	case numerical_type::float32:
		return read_value<float>(data);
	case numerical_type::float64:
		return read_value<double>(data);
	default:
		throw std::invalid_argument(
			"measure_reduction_lines: Expected a numerical array."
		);
	}
}

void add_component(reduction_line &line, std::size_t part, double value)
{
	if (!std::isfinite(value))
	{
		return;
	}

	line.magnitudes[part] += std::abs(value);
	line.sums[part] += value;
	line.are_whole[part] = line.are_whole[part] && value == std::floor(value);
}

void add_factor(product_line &line, double modulus)
{
	if (!std::isfinite(modulus))
	{
		line.has_non_finite = true;
		return;
	}
	if (modulus == 0.0)
	{
		line.has_zero = true;
		return;
	}

	const auto exponent = std::log2(modulus);
	line.log2_modulus += exponent;
	if (exponent > 0.0)
	{
		line.log2_largest += exponent;
	}
	else
	{
		line.log2_smallest += exponent;
	}
}

/// Add an element to the line of a logarithm of a sum of exponentials.
void add_exponent(logsumexp_line &line, double value) noexcept
{
	++line.count;
	if (std::isnan(value))
	{
		line.has_nan = true;
		return;
	}
	if (std::isinf(value))
	{
		line.has_positive_infinity = line.has_positive_infinity || value > 0;
		return;
	}

	++line.finite_count;
	if (line.finite_count == 1)
	{
		line.largest = value;
		line.total = 1.0;
		return;
	}
	if (value > line.largest)
	{
		// Every term is rescaled to the new largest, and moves that much
		// further below it.
		const auto rise = value - line.largest;
		const auto scale = std::exp(-rise);
		// Terms that far below vanish, however far they moved.
		line.spread = scale == 0.0
			? 0.0
			: (line.spread + line.total * rise) * scale;
		line.total = line.total * scale + 1.0;
		line.largest = value;
		return;
	}

	const auto distance = line.largest - value;
	const auto term = std::exp(-distance);
	line.total += term;
	if (term > 0.0)
	{
		line.spread += term * distance;
	}
}

/**
 * Call `prepare(count)` with the number of lines, one per element of the
 * output in row-major order over the axes kept, and then `visit(line,
 * data)` for each element of an array, with the line it folds into.
 */
template <typename Visit, typename Prepare>
void walk_lines(
	const_array_ref input,
	span<const std::size_t> axes,
	Visit &&visit,
	Prepare &&prepare
)
{
	const auto &descriptor = input.get_descriptor();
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

	prepare(line_count);
	const auto element_count = layout.compute_element_count();
	if (element_count == 0)
	{
		return;
	}

	const auto *const base = static_cast<const unsigned char*>(
		get_host_data(input)
	);
	const auto element_size =
		static_cast<std::ptrdiff_t>(get_size(descriptor.get_data_type()));
	std::vector<std::size_t> index(rank, 0);
	std::ptrdiff_t offset = layout.get_offset();
	std::size_t line = 0;
	for (std::size_t element = 0; element < element_count; ++element)
	{
		visit(line, base + offset * element_size);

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
}

/// Check that an array's element type is one the lines can read.
void require_numerical(numerical_type type)
{
	if (type == numerical_type::char8 || get_size(type) == 0)
	{
		throw std::invalid_argument(
			"measure_reduction_lines: Expected a numerical array."
		);
	}
}

} // anonymous namespace

std::vector<reduction_line> measure_reduction_lines(
	const_array_ref input,
	span<const std::size_t> axes
)
{
	const auto type = input.get_descriptor().get_data_type();
	require_numerical(type);
	const auto component_type = make_real(type);
	const auto component_size = get_size(component_type);
	const auto part_count = get_size(type) / component_size;

	std::vector<reduction_line> lines;
	walk_lines(
		input,
		axes,
		[&] (std::size_t line, const unsigned char *data)
		{
			auto &current = lines[line];
			++current.count;
			for (std::size_t part = 0; part < part_count; ++part)
			{
				add_component(
					current,
					part,
					read_component(component_type, data + part * component_size)
				);
			}
		},
		[&] (std::size_t count) { lines.resize(count); }
	);
	return lines;
}

std::vector<product_line> measure_product_lines(
	const_array_ref input,
	span<const std::size_t> axes
)
{
	const auto type = input.get_descriptor().get_data_type();
	require_numerical(type);
	const auto component_type = make_real(type);
	const auto component_size = get_size(component_type);
	const bool is_complex = get_size(type) != component_size;

	std::vector<product_line> lines;
	walk_lines(
		input,
		axes,
		[&] (std::size_t line, const unsigned char *data)
		{
			auto &current = lines[line];
			++current.count;
			const auto real = read_component(component_type, data);
			const auto imaginary = is_complex
				? read_component(component_type, data + component_size)
				: 0.0;
			add_factor(current, std::hypot(real, imaginary));
		},
		[&] (std::size_t count) { lines.resize(count); }
	);
	return lines;
}

std::vector<logsumexp_line> measure_logsumexp_lines(
	const_array_ref input,
	span<const std::size_t> axes
)
{
	const auto type = input.get_descriptor().get_data_type();
	if (get_category(type) != numerical_type_category::floating_point)
	{
		throw std::invalid_argument(
			"measure_logsumexp_lines: Expected a real floating point array."
		);
	}

	std::vector<logsumexp_line> lines;
	walk_lines(
		input,
		axes,
		[&] (std::size_t line, const unsigned char *data)
		{
			add_exponent(lines[line], read_component(type, data));
		},
		[&] (std::size_t count) { lines.resize(count); }
	);
	return lines;
}

} // namespace cuda
} // namespace rexlib
