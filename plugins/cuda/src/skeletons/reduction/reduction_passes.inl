// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_passes.hpp"

#include "../../hardware/launch_context.hpp"
#include "../../loops/flat_layout.hpp"

namespace rexlib
{
namespace cuda
{

template <std::size_t Inputs, std::size_t Counters>
inline
void run_reduction_passes(
	const reduction_plan &plan,
	const reduction_launcher<Inputs, Counters> &launcher,
	void *output,
	const std::array<const void*, Inputs> &inputs,
	void *scratch,
	const launch_context &context
)
{
	const auto &kept = plan.get_kept_layout();
	const auto &reduced = plan.get_reduced_layout();
	// A reduced layout without elements has no launch to place: the pass
	// then folds nothing, over a layout of no axes.
	const bool is_reduced_empty = reduced.get_launch_count() == 0;
	const auto reduced_launch_count = is_reduced_empty
		? std::size_t(1)
		: reduced.get_launch_count();
	const auto passes = plan.get_passes();
	for (std::size_t kept_launch = 0; kept_launch < kept.get_launch_count();
		++kept_launch)
	{
		const auto kept_layout =
			kept.template make_flat_layout<Inputs + 1>(kept_launch);
		for (const auto &planned : passes)
		{
			const auto grid_size =
				make_reduction_grid_size(planned, context.get_profile());
			const auto launches = planned.source == reduction_source::operands
				? reduced_launch_count
				: 1;
			for (std::size_t launch = 0; launch < launches; ++launch)
			{
				auto pass = planned;
				pass.accumulate = launch != 0;
				launcher.launch(
					context.get_stream(),
					grid_size,
					pass,
					kept_layout,
					is_reduced_empty
						? flat_layout<Inputs + Counters>()
						: reduced.template make_flat_layout<Inputs + Counters>(
							launch
						),
					output,
					inputs,
					scratch
				);
			}
		}
	}
}

} // namespace cuda
} // namespace rexlib
