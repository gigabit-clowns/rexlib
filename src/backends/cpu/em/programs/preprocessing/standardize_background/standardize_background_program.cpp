// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/preprocessing/standardize_background_operation.hpp>

#include "centred_ball.hpp"
#include "standardize_background_kernel.hpp"

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/skeletons/batched_core/core_reduce_map_kernel_factory.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <rexlib/core/span.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct standardize_background_kernel_factory
{
	template <typename... Outs, typename... Ins>
	standardize_background_kernel operator()(
		const em::standardize_background_operation &operation,
		type_list<Outs...>,
		type_list<Ins...>,
		const batched_core_layout_plan &plan
	) const
	{
		const auto extents = plan.get_frame().get_core_extents();
		return standardize_background_kernel(
			centred_ball(make_span(extents), operation.get_radius()),
			operation.get_lower_bound(),
			operation.get_upper_bound()
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	standardize_background,
	batched_core_program_builder<
		em::standardize_background_operation,
		core_reduce_map_kernel_factory<
			standardize_background_kernel_factory,
			multidimensional_index_tag,
			linear_index_tag
		>,
		rule_always_supported,
		linear_index_tag
	>
);

} // namespace cpu
} // namespace rexlib
