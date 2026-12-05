// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/power/softmax_operation.hpp>

#include "softmax_kernel.hpp"

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/skeletons/batched_core/core_reduce_map_kernel_factory.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/meta/type_list.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct softmax_kernel_factory
{
	template <typename... Outs, typename... Ins>
	softmax_kernel operator()(
		const ops::softmax_operation& /*operation*/,
		type_list<Outs...>,
		type_list<Ins...>,
		const batched_core_layout_plan& /*plan*/
	) const
	{
		return softmax_kernel();
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	softmax,
	batched_core_program_builder<
		ops::softmax_operation,
		core_reduce_map_kernel_factory<softmax_kernel_factory>
	>
);

} // namespace cpu
} // namespace rexlib
