// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/skeletons/batched_core/core_reduction_layout_plan.hpp>

#include <backends/cpu/loops/layouts/index_operands.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>

#include <stdexcept>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cpu
{

template <typename ReductionIndexing>
core_reduction_layout_plan::core_reduction_layout_plan(
	const batched_core_layout_plan &plan,
	span<const std::size_t> core_inputs,
	std::size_t statistic_count,
	ReductionIndexing reduction_indexing
)
{
	if (core_inputs.empty())
	{
		throw std::invalid_argument(
			"core_reduction_layout_plan: No input operand carries the core "
			"of the outputs."
		);
	}

	const auto core_extents = plan.get_frame().get_core_extents();

	joint_layout_builder scalar_builder;
	joint_layout_builder reduced_builder;
	scalar_builder.set_extents(span<const std::size_t>());
	reduced_builder.set_extents(make_span(core_extents));

	for (const auto input : core_inputs)
	{
		reduced_builder.add_operand(
			make_span(core_extents),
			plan.get_input_core_strides(input),
			0
		);
		scalar_builder.add_operand(
			span<const std::size_t>(),
			span<const std::ptrdiff_t>(),
			0
		);
	}
	add_index_operands(
		reduced_builder,
		make_span(core_extents),
		reduction_indexing
	);
	for (std::size_t s = 0; s < statistic_count; ++s)
	{
		scalar_builder.add_operand(
			span<const std::size_t>(),
			span<const std::ptrdiff_t>(),
			0
		);
	}

	m_scalar_layout = scalar_builder.build();
	m_reduced_layout = reduced_builder.build();
}

const joint_layout&
core_reduction_layout_plan::get_scalar_layout() const noexcept
{
	return m_scalar_layout;
}

const joint_layout&
core_reduction_layout_plan::get_reduced_layout() const noexcept
{
	return m_reduced_layout;
}

#define REXLIB_INSTANTIATE_CORE_REDUCTION_LAYOUT_PLAN(reduction) \
	template core_reduction_layout_plan::core_reduction_layout_plan( \
		const batched_core_layout_plan&, \
		span<const std::size_t>, \
		std::size_t, \
		reduction \
	)

REXLIB_INSTANTIATE_CORE_REDUCTION_LAYOUT_PLAN(no_index_tag);
REXLIB_INSTANTIATE_CORE_REDUCTION_LAYOUT_PLAN(linear_index_tag);
REXLIB_INSTANTIATE_CORE_REDUCTION_LAYOUT_PLAN(multidimensional_index_tag);

#undef REXLIB_INSTANTIATE_CORE_REDUCTION_LAYOUT_PLAN

} // namespace cpu
} // namespace rexlib
