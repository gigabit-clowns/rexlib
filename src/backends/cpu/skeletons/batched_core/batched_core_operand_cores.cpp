// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/skeletons/batched_core/batched_core_operand_cores.hpp>

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>

namespace rexlib
{
namespace cpu
{

operand_core get_output_core(
	const batched_core_layout_plan &plan,
	std::size_t output
) noexcept
{
	const auto extents = plan.get_frame().get_core_extents();
	return make_operand_core(
		make_span(extents),
		plan.get_output_core_strides(output)
	);
}

operand_core get_input_core(
	const batched_core_layout_plan &plan,
	std::size_t input
) noexcept
{
	return make_operand_core(
		plan.get_input_core_extents(input),
		plan.get_input_core_strides(input)
	);
}

} // namespace cpu
} // namespace rexlib
