// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>

namespace rexlib
{

class operand_descriptor;

namespace cpu
{

/**
 * @brief The layouts a reduction over the core of a batch element walks.
 *
 * The reductions fold the core of the inputs carrying the core of the
 * outputs, at each batch element the batch layout of a
 * batched_core_layout_plan places them at, through the scalar layout and
 * the reduced layout.
 */
class core_reduction_layout_plan
{
public:
	/**
	 * @brief Plan the reductions over the core of a batch plan.
	 *
	 * @tparam ReductionIndexing The index operands added to the reduced
	 * layout: no_index_tag, linear_index_tag or multidimensional_index_tag,
	 * over the core axes in ascending order.
	 * @param plan The batch plan, whose core inputs are @p core_inputs.
	 * @param core_inputs The inputs carrying the core of the outputs,
	 * ascending. At least one.
	 * @param statistic_count The number of statistics each reduction
	 * produces.
	 * @param reduction_indexing Selects the index operands of the reduced
	 * layout.
	 * @throws std::invalid_argument When no input carries the core of the
	 * outputs.
	 */
	template <typename ReductionIndexing>
	core_reduction_layout_plan(
		const batched_core_layout_plan &plan,
		span<const std::size_t> core_inputs,
		std::size_t statistic_count,
		ReductionIndexing reduction_indexing
	);

	core_reduction_layout_plan(
		const core_reduction_layout_plan &other
	) = delete;
	core_reduction_layout_plan(core_reduction_layout_plan &&other) noexcept =
		default;
	~core_reduction_layout_plan() = default;

	core_reduction_layout_plan&
	operator=(const core_reduction_layout_plan &other) = delete;
	core_reduction_layout_plan&
	operator=(core_reduction_layout_plan &&other) noexcept = default;

	/**
	 * @brief Get the layout of rank 0 a reduction writes its statistics
	 * through.
	 *
	 * Its operands are the inputs carrying the core of the outputs, in
	 * order, followed by one operand per statistic.
	 *
	 * @return const joint_layout& The scalar layout.
	 */
	const joint_layout& get_scalar_layout() const noexcept;

	/**
	 * @brief Get the layout a reduction folds the core axes through.
	 *
	 * Its operands are the inputs carrying the core of the outputs, in
	 * order, followed by the index operands the plan was asked for.
	 *
	 * @return const joint_layout& The reduced layout.
	 */
	const joint_layout& get_reduced_layout() const noexcept;

private:
	joint_layout m_scalar_layout;
	joint_layout m_reduced_layout;
};

} // namespace cpu
} // namespace rexlib
