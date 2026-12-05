// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/indexing/take_along_axis_operation.hpp>

#include "take_along_axis_kernel.hpp"

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/lookup/lookup_layout_plan.hpp>
#include <backends/cpu/skeletons/lookup/lookup_program_builder.hpp>

#include <rexlib/core/meta/type_list.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct take_along_axis_kernel_factory
{
	template <typename... Outs, typename... Ins>
	take_along_axis_kernel operator()(
		const ops::take_along_axis_operation& /*operation*/,
		type_list<Outs...>,
		type_list<Ins...>,
		const lookup_layout_plan &plan
	) const
	{
		const auto &line = plan.get_input_core(0);
		return take_along_axis_kernel(
			line.get_stride(0),
			line.get_extent(0)
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	take_along_axis,
	lookup_program_builder<
		ops::take_along_axis_operation,
		take_along_axis_kernel_factory
	>
);

} // namespace cpu
} // namespace rexlib
