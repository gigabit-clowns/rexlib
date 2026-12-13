// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/spectrum/resize_half_spectrum_2d_operation.hpp>

#include "resize_half_spectrum_2d_kernel.hpp"

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_operand_cores.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/meta/type_list.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct resize_half_spectrum_2d_kernel_factory
{
	template <typename Element>
	resize_half_spectrum_2d_kernel<Element> operator()(
		const em::resize_half_spectrum_2d_operation& /*operation*/,
		type_list<Element>,
		type_list<Element>,
		const batched_core_layout_plan &plan
	) const
	{
		return resize_half_spectrum_2d_kernel<Element>(
			get_output_core(plan, 0),
			get_input_core(plan, 0)
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	resize_half_spectrum_2d,
	batched_core_program_builder<
		em::resize_half_spectrum_2d_operation,
		resize_half_spectrum_2d_kernel_factory
	>
);

} // namespace cpu
} // namespace rexlib
