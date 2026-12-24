// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/skeletons/batched_core/batched_core_indexing_tags.hpp>

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/index_array.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/shape_rule/core_input_indices.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <vector>

namespace rexlib
{
namespace test
{

/**
 * @brief The extents of the half spectrum of a signal of @p extent samples
 * along each of @p rank axes.
 */
inline
std::vector<std::size_t> half_spectrum_extents(
	std::size_t rank,
	std::size_t extent
)
{
	std::vector<std::size_t> extents(rank, extent);
	extents.back() = extent / 2 + 1;
	return extents;
}

/**
 * @brief The number of elements of an array of some extents.
 */
inline
std::size_t count_elements(const std::vector<std::size_t> &extents)
{
	std::size_t count = 1;
	for (const auto extent : extents)
	{
		count *= extent;
	}
	return count;
}

/**
 * @brief The signed frequency of an element of an axis of @p extent
 * elements.
 */
inline
double signed_frequency(std::size_t index, std::size_t extent)
{
	return index < (extent + 1) / 2
		? static_cast<double>(index)
		: static_cast<double>(index) - static_cast<double>(extent);
}

/**
 * @brief The shell of an element of a half spectrum, with a square root.
 *
 * @param indices The index of the element along every axis.
 * @param extent The number of samples along each axis of the signal.
 */
inline
std::size_t reference_shell(
	const std::vector<std::size_t> &indices,
	std::size_t extent
)
{
	double squared_radius = 0;
	for (std::size_t axis = 0; axis + 1 < indices.size(); ++axis)
	{
		const auto frequency = signed_frequency(indices[axis], extent);
		squared_radius += frequency * frequency;
	}
	const auto column = static_cast<double>(indices.back());
	squared_radius += column * column;

	return static_cast<std::size_t>(
		std::floor(std::sqrt(squared_radius) + 0.5)
	);
}

/**
 * @brief The row-major indices of the element at a position of a half
 * spectrum.
 */
inline
std::vector<std::size_t> unravel(
	std::size_t position,
	const std::vector<std::size_t> &extents
)
{
	std::vector<std::size_t> indices(extents.size());
	for (auto axis = extents.size(); axis-- > 0;)
	{
		indices[axis] = position % extents[axis];
		position /= extents[axis];
	}
	return indices;
}

/**
 * @brief Plan the program of an operation whose operands have no batch
 * axes.
 *
 * @tparam Op The operation, of one output.
 * @tparam CoreIndexing The index within the core.
 * @param output_extents The extents of the output, all of them core axes.
 * @param input_layouts The layout of each input.
 */
template <typename Op, typename CoreIndexing>
batched_core_layout_plan make_strided_core_plan(
	const std::vector<std::size_t> &output_extents,
	const std::vector<strided_layout> &input_layouts,
	CoreIndexing core_indexing
)
{
	using shape_rule_type = typename Op::shape_rule_type;

	std::vector<std::size_t> axes(output_extents.size());
	std::iota(axes.begin(), axes.end(), std::size_t(0));
	const auto core_inputs =
		make_index_array(typename core_input_indices<shape_rule_type>::type());
	const std::array<operand_descriptor, 1> outputs = {{
		operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(output_extents)),
			numerical_type::float64,
			nullptr
		)
	}};
	std::vector<operand_descriptor> inputs;
	for (const auto &layout : input_layouts)
	{
		inputs.emplace_back(layout, numerical_type::float64, nullptr);
	}

	return batched_core_layout_plan(
		core_frame(output_extents, make_span(axes)),
		make_span(outputs),
		make_span(inputs),
		shape_rule_descriptor_of<shape_rule_type>::get().get_input_cores(),
		shape_rule_descriptor_of<shape_rule_type>::get().get_placement(),
		make_span(core_inputs.data(), core_inputs.size()),
		cpu::to_batched_core_indexing(core_indexing)
	);
}

/**
 * @brief Plan the program of an operation whose operands have no batch
 * axes and are contiguous.
 *
 * @tparam Op The operation, of one output and one input.
 * @tparam CoreIndexing The index within the core.
 * @param output_extents The extents of the output, all of them core axes.
 * @param input_extents The extents of the input.
 */
template <typename Op, typename CoreIndexing>
batched_core_layout_plan make_core_plan(
	const std::vector<std::size_t> &output_extents,
	const std::vector<std::size_t> &input_extents,
	CoreIndexing core_indexing
)
{
	return make_strided_core_plan<Op>(
		output_extents,
		{ strided_layout::make_contiguous_layout(make_span(input_extents)) },
		core_indexing
	);
}

} // namespace test
} // namespace rexlib
