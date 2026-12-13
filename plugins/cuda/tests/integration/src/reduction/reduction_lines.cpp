// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_lines.hpp"

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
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
	line.squares[part] += value * value;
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

/// Add a term of a contraction, the product of two factors, negated or
/// not, to a part of its line. A term that is not finite counts only when
/// its factors are, as an overflow, and one that double rounds is not a
/// whole number, whatever it rounds to: nor is a product of two nonzero
/// factors that underflows to zero, whose residue underflows too.
void add_term(
	reduction_line &line,
	std::size_t part,
	double x,
	double y,
	bool is_negated,
	bool are_factors_finite
)
{
	const auto product = x * y;
	if (!std::isfinite(product))
	{
		if (are_factors_finite)
		{
			line.magnitudes[part] = std::numeric_limits<double>::infinity();
		}
		return;
	}

	add_component(line, part, is_negated ? -product : product);
	if (std::fma(x, y, -product) != 0.0 ||
		(product == 0.0 && x != 0.0 && y != 0.0))
	{
		line.are_whole[part] = false;
	}
}

/// The extents and strides of an array aligned at its last axis to a
/// rank, with no stride along an axis it lacks or broadcasts.
void align_operand(
	const_array_ref operand,
	std::size_t rank,
	std::vector<std::size_t> &extents,
	std::vector<std::ptrdiff_t> &strides
)
{
	std::vector<std::size_t> own_extents;
	std::vector<std::ptrdiff_t> own_strides;
	const auto &layout = operand.get_descriptor().get_layout();
	layout.get_extents(own_extents);
	layout.get_strides(own_strides);

	extents.assign(rank, 1);
	strides.assign(rank, 0);
	const auto shift = rank - own_extents.size();
	for (std::size_t axis = 0; axis < own_extents.size(); ++axis)
	{
		extents[shift + axis] = own_extents[axis];
		strides[shift + axis] = own_extents[axis] == 1 ? 0 : own_strides[axis];
	}
}

/// An operand of a contraction aligned to the rank of the space: where
/// its elements are, and its extents and strides in elements.
struct aligned_operand
{
	const unsigned char *base = nullptr;
	std::ptrdiff_t offset = 0;
	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
};

/// Align an array on the host to a rank.
aligned_operand align(const_array_ref operand, std::size_t rank)
{
	aligned_operand result;
	result.base = static_cast<const unsigned char*>(get_host_data(operand));
	result.offset = operand.get_descriptor().get_layout().get_offset();
	align_operand(operand, rank, result.extents, result.strides);
	return result;
}

/// Measure the lines of a contraction of two aligned operands along one
/// axis, the first conjugated or not, as @ref measure_vecdot_lines
/// describes.
std::vector<reduction_line> measure_pair_lines(
	numerical_type type,
	const aligned_operand &left,
	const aligned_operand &right,
	std::size_t axis,
	bool is_conjugated
)
{
	const auto component_type = make_real(type);
	const auto component_size = get_size(component_type);
	const bool is_complex = get_size(type) != component_size;
	const auto rank = left.extents.size();

	// The broadcast extents, and the step in the output of a step along
	// each axis: row-major over every axis but the contracted one.
	std::vector<std::size_t> extents(rank, 1);
	std::vector<std::size_t> output_steps(rank, 0);
	std::size_t line_count = 1;
	std::size_t element_count = 1;
	for (std::size_t current = rank; current-- > 0;)
	{
		const auto l = left.extents[current];
		const auto r = right.extents[current];
		if (l != r && l != 1 && r != 1)
		{
			throw std::invalid_argument(
				"measure_pair_lines: Expected operands that broadcast."
			);
		}
		extents[current] = l == 1 ? r : l;
		element_count *= extents[current];
		if (current != axis)
		{
			output_steps[current] = line_count;
			line_count *= extents[current];
		}
	}

	std::vector<reduction_line> lines(line_count);
	if (element_count == 0)
	{
		return lines;
	}

	const auto *const left_base = left.base;
	const auto *const right_base = right.base;
	const auto element_size = static_cast<std::ptrdiff_t>(get_size(type));
	std::ptrdiff_t left_offset = left.offset;
	std::ptrdiff_t right_offset = right.offset;
	std::vector<std::size_t> index(rank, 0);
	std::size_t line = 0;
	for (std::size_t element = 0; element < element_count; ++element)
	{
		const auto *const x = left_base + left_offset * element_size;
		const auto *const y = right_base + right_offset * element_size;
		auto &current = lines[line];
		++current.count;
		const auto a = read_component(component_type, x);
		const auto c = read_component(component_type, y);
		if (!is_complex)
		{
			add_term(
				current,
				0,
				a,
				c,
				false,
				std::isfinite(a) && std::isfinite(c)
			);
		}
		else
		{
			const auto b = read_component(component_type, x + component_size);
			const auto d = read_component(component_type, y + component_size);
			const bool are_finite = std::isfinite(a) && std::isfinite(b) &&
				std::isfinite(c) && std::isfinite(d);
			add_term(current, 0, a, c, false, are_finite);
			add_term(current, 0, b, d, !is_conjugated, are_finite);
			add_term(current, 1, a, d, false, are_finite);
			add_term(current, 1, b, c, is_conjugated, are_finite);
		}

		// Step the index in row-major order.
		for (std::size_t step = rank; step-- > 0;)
		{
			++index[step];
			left_offset += left.strides[step];
			right_offset += right.strides[step];
			line += output_steps[step];
			if (index[step] < extents[step])
			{
				break;
			}
			const auto back = static_cast<std::ptrdiff_t>(index[step]);
			left_offset -= left.strides[step] * back;
			right_offset -= right.strides[step] * back;
			line -= output_steps[step] * index[step];
			index[step] = 0;
		}
	}
	return lines;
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

void walk_prefix_lines(
	const_array_ref input,
	std::size_t axis,
	const std::function<void(
		std::size_t,
		const reduction_line&,
		const std::array<double, 2>&
	)> &visit
)
{
	const auto type = input.get_descriptor().get_data_type();
	require_numerical(type);
	const auto component_type = make_real(type);
	const auto component_size = get_size(component_type);
	const auto part_count = get_size(type) / component_size;

	const std::size_t *const axes = &axis;
	std::vector<reduction_line> lines;
	walk_lines(
		input,
		make_span(axes, 1),
		[&] (std::size_t line, const unsigned char *data)
		{
			auto &current = lines[line];
			++current.count;
			std::array<double, 2> components = {};
			for (std::size_t part = 0; part < part_count; ++part)
			{
				components[part] =
					read_component(component_type, data + part * component_size);
				add_component(current, part, components[part]);
			}
			visit(line, current, components);
		},
		[&] (std::size_t count) { lines.resize(count); }
	);
}

std::vector<line_element> list_line_elements(
	const_array_ref input,
	span<const std::size_t> axes
)
{
	const auto type = input.get_descriptor().get_data_type();
	if (get_category(type) != numerical_type_category::floating_point)
	{
		throw std::invalid_argument(
			"list_line_elements: Expected a real floating point array."
		);
	}

	std::vector<line_element> elements;
	elements.reserve(
		input.get_descriptor().get_layout().compute_element_count()
	);
	walk_lines(
		input,
		axes,
		[&] (std::size_t line, const unsigned char *data)
		{
			line_element element;
			element.line = line;
			element.value = read_component(type, data);
			elements.push_back(element);
		},
		[] (std::size_t /*count*/) {}
	);
	return elements;
}

std::vector<reduction_line> measure_vecdot_lines(
	const_array_ref left,
	const_array_ref right,
	std::size_t axis
)
{
	const auto type = left.get_descriptor().get_data_type();
	require_numerical(type);
	if (right.get_descriptor().get_data_type() != type)
	{
		throw std::invalid_argument(
			"measure_vecdot_lines: Expected arrays of one type."
		);
	}

	const auto rank = std::max(
		left.get_descriptor().get_layout().get_rank(),
		right.get_descriptor().get_layout().get_rank()
	);
	if (axis >= rank)
	{
		throw std::invalid_argument(
			"measure_vecdot_lines: Expected an axis below the rank."
		);
	}
	return measure_pair_lines(
		type,
		align(left, rank),
		align(right, rank),
		axis,
		true
	);
}

std::vector<reduction_line> measure_matrix_product_lines(
	const_array_ref left,
	const_array_ref right,
	matrix_product_form form
)
{
	const auto type = left.get_descriptor().get_data_type();
	require_numerical(type);
	if (right.get_descriptor().get_data_type() != type)
	{
		throw std::invalid_argument(
			"measure_matrix_product_lines: Expected arrays of one type."
		);
	}
	const bool is_left_matrix = form != matrix_product_form::vector_matrix;
	const bool is_right_matrix = form != matrix_product_form::matrix_vector;
	const auto left_rank = left.get_descriptor().get_layout().get_rank();
	const auto right_rank = right.get_descriptor().get_layout().get_rank();
	if (left_rank < (is_left_matrix ? 2U : 1U) ||
		right_rank < (is_right_matrix ? 2U : 1U))
	{
		throw std::invalid_argument(
			"measure_matrix_product_lines: Expected operands of the rank of "
			"their cores."
		);
	}

	// Each operand over (batch..., rows of the left, columns of the right,
	// contracted), one element along the axes it does not have.
	auto left_view = align(left, left_rank);
	auto right_view = align(right, right_rank);
	if (is_right_matrix)
	{
		left_view.extents.insert(left_view.extents.end() - 1, 1);
		left_view.strides.insert(left_view.strides.end() - 1, 0);
		std::swap(
			right_view.extents[right_rank - 1],
			right_view.extents[right_rank - 2]
		);
		std::swap(
			right_view.strides[right_rank - 1],
			right_view.strides[right_rank - 2]
		);
	}
	if (is_left_matrix)
	{
		const auto core = is_right_matrix ? 2 : 1;
		right_view.extents.insert(right_view.extents.end() - core, 1);
		right_view.strides.insert(right_view.strides.end() - core, 0);
	}

	const auto rank =
		std::max(left_view.extents.size(), right_view.extents.size());
	for (auto *view : { &left_view, &right_view })
	{
		const auto lead = rank - view->extents.size();
		view->extents.insert(view->extents.begin(), lead, 1);
		view->strides.insert(view->strides.begin(), lead, 0);
	}
	return measure_pair_lines(
		type,
		left_view,
		right_view,
		rank - 1,
		form == matrix_product_form::vector_matrix
	);
}

std::vector<reduction_line> measure_cross_lines(
	const_array_ref left,
	const_array_ref right,
	std::size_t axis
)
{
	const auto type = left.get_descriptor().get_data_type();
	require_numerical(type);
	if (right.get_descriptor().get_data_type() != type)
	{
		throw std::invalid_argument(
			"measure_cross_lines: Expected arrays of one type."
		);
	}
	const auto component_type = make_real(type);
	const auto component_size = get_size(component_type);
	const bool is_complex = get_size(type) != component_size;

	const auto rank = std::max(
		left.get_descriptor().get_layout().get_rank(),
		right.get_descriptor().get_layout().get_rank()
	);
	if (axis >= rank)
	{
		throw std::invalid_argument(
			"measure_cross_lines: Expected an axis below the rank."
		);
	}
	std::vector<std::size_t> left_extents;
	std::vector<std::ptrdiff_t> left_strides;
	std::vector<std::size_t> right_extents;
	std::vector<std::ptrdiff_t> right_strides;
	align_operand(left, rank, left_extents, left_strides);
	align_operand(right, rank, right_extents, right_strides);
	if (left_extents[axis] != 3 || right_extents[axis] != 3)
	{
		throw std::invalid_argument(
			"measure_cross_lines: Expected three components along the axis."
		);
	}

	std::vector<std::size_t> extents(rank, 1);
	std::size_t element_count = 1;
	for (std::size_t current = 0; current < rank; ++current)
	{
		const auto l = left_extents[current];
		const auto r = right_extents[current];
		if (l != r && l != 1 && r != 1)
		{
			throw std::invalid_argument(
				"measure_cross_lines: Expected arrays that broadcast."
			);
		}
		extents[current] = l == 1 ? r : l;
		element_count *= extents[current];
	}

	const auto *const left_base =
		static_cast<const unsigned char*>(get_host_data(left));
	const auto *const right_base =
		static_cast<const unsigned char*>(get_host_data(right));
	const auto element_size = static_cast<std::ptrdiff_t>(get_size(type));

	// Add the pair x·y of a component, negated or not.
	const auto add_pair = [&] (
		reduction_line &line,
		const unsigned char *x,
		const unsigned char *y,
		bool is_negated
	)
	{
		++line.count;
		const auto a = read_component(component_type, x);
		const auto c = read_component(component_type, y);
		if (!is_complex)
		{
			add_term(
				line,
				0,
				a,
				c,
				is_negated,
				std::isfinite(a) && std::isfinite(c)
			);
			return;
		}
		const auto b = read_component(component_type, x + component_size);
		const auto d = read_component(component_type, y + component_size);
		const bool are_finite = std::isfinite(a) && std::isfinite(b) &&
			std::isfinite(c) && std::isfinite(d);
		add_term(line, 0, a, c, is_negated, are_finite);
		add_term(line, 0, b, d, !is_negated, are_finite);
		add_term(line, 1, a, d, is_negated, are_finite);
		add_term(line, 1, b, c, is_negated, are_finite);
	};

	std::vector<reduction_line> lines(element_count);
	std::vector<std::size_t> index(rank, 0);
	for (std::size_t element = 0; element < element_count; ++element)
	{
		// The first component of each vector of the element.
		std::ptrdiff_t left_offset =
			left.get_descriptor().get_layout().get_offset();
		std::ptrdiff_t right_offset =
			right.get_descriptor().get_layout().get_offset();
		for (std::size_t current = 0; current < rank; ++current)
		{
			if (current != axis)
			{
				const auto i = static_cast<std::ptrdiff_t>(index[current]);
				left_offset += left_strides[current] * i;
				right_offset += right_strides[current] * i;
			}
		}
		const auto component = [&] (
			const unsigned char *base,
			std::ptrdiff_t offset,
			std::ptrdiff_t stride,
			std::size_t k
		)
		{
			return base + (offset + stride * static_cast<std::ptrdiff_t>(k)) *
				element_size;
		};

		const auto i = index[axis];
		const auto next = (i + 1) % 3;
		const auto after = (i + 2) % 3;
		auto &line = lines[element];
		add_pair(
			line,
			component(left_base, left_offset, left_strides[axis], next),
			component(right_base, right_offset, right_strides[axis], after),
			false
		);
		add_pair(
			line,
			component(left_base, left_offset, left_strides[axis], after),
			component(right_base, right_offset, right_strides[axis], next),
			true
		);

		// Step the index in row-major order.
		for (std::size_t step = rank; step-- > 0;)
		{
			if (++index[step] < extents[step])
			{
				break;
			}
			index[step] = 0;
		}
	}
	return lines;
}

} // namespace cuda
} // namespace rexlib
