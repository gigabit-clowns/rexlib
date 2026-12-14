// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/reduction_layout_plan.hpp>
#include <rexlib/core/span.hpp>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The space of a reduction over the axes the operation names.
 *
 * The inputs are seen as they are, and the shape rule reads the reduced
 * axes and the keeping of dimensions from the parameters of the
 * operation, as for `sum` and `vecdot`.
 */
struct named_reduction_space
{
	/**
	 * @brief Plan the layouts of the reduction.
	 *
	 * @tparam Op The operation.
	 * @param operation The operation.
	 * @param output_descriptors The descriptor of the output.
	 * @param input_descriptors The descriptors of the inputs.
	 * @param counted Whether the reduced layout holds after the inputs the
	 * counter of every reduced axis (@ref make_reduction_counter).
	 * @return reduction_layout_plan The layouts.
	 */
	template <typename Op>
	static reduction_layout_plan make_layouts(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		bool counted
	);
};

/**
 * @brief The space of a reduction that contracts the cores of the inputs.
 *
 * The inputs are seen over the space of @ref core_contraction, from the
 * shape rule of the operation, and its contracted axes are reduced, as for
 * `matmul`, `matvec` and `vecmat`.
 */
struct core_contraction_space
{
	/**
	 * @brief Plan the layouts of the reduction.
	 *
	 * @tparam Op The operation.
	 * @param operation The operation. Not read.
	 * @param output_descriptors The descriptor of the output.
	 * @param input_descriptors The descriptors of the inputs.
	 * @param counted Whether the reduced layout holds after the inputs the
	 * counter of every contracted axis (@ref make_reduction_counter).
	 * @return reduction_layout_plan The layouts.
	 * @throws std::invalid_argument As @ref core_contraction does.
	 */
	template <typename Op>
	static reduction_layout_plan make_layouts(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		bool counted
	);
};

} // namespace cuda
} // namespace rexlib

#include "reduction_space.inl"
