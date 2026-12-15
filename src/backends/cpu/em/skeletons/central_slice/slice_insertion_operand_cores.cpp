// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/em/skeletons/central_slice/slice_insertion_operand_cores.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/dispatch/slice_insertion_layout_plan.hpp>

namespace rexlib
{
namespace cpu
{

operand_core get_output_core(
	const slice_insertion_layout_plan &plan,
	std::size_t output
) noexcept
{
	return make_operand_core(
		plan.get_output_core_extents(output),
		plan.get_output_core_strides(output)
	);
}

operand_core get_input_core(
	const slice_insertion_layout_plan &plan,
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
