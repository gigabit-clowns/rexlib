// SPDX-License-Identifier: GPL-3.0-only

#include "fourier_passes.hpp"

#include "../../hardware/launch_context.hpp"
#include "../../loops/launch_geometry.hpp"

#include <cstddef>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Issue a launch for each position of the axes the host walks.
template <typename Launch>
void for_each_launch(
	const kernel_layout &layout,
	const launch_context &context,
	const Launch &launch
)
{
	const auto launch_count = layout.get_launch_count();
	if (launch_count == 0)
	{
		return;
	}
	const auto geometry = make_launch_geometry(
		layout.get_kernel_element_count(),
		context.get_profile()
	);
	for (std::size_t index = 0; index < launch_count; ++index)
	{
		launch(geometry, layout.make_flat_layout<2>(index));
	}
}

} // anonymous namespace

void run_fourier_copy(
	copy_launcher launcher,
	const kernel_layout &layout,
	void *destination,
	const void *source,
	const launch_context &context
)
{
	for_each_launch(
		layout,
		context,
		[&](const launch_geometry &geometry, const flat_layout<2> &flat)
		{
			launcher(
				context.get_stream(),
				geometry,
				flat,
				destination,
				source
			);
		}
	);
}

void run_fourier_scale(
	fourier_scale_launcher launcher,
	const kernel_layout &layout,
	void *destination,
	const void *source,
	double factor,
	const launch_context &context
)
{
	for_each_launch(
		layout,
		context,
		[&](const launch_geometry &geometry, const flat_layout<2> &flat)
		{
			launcher(
				context.get_stream(),
				geometry,
				flat,
				destination,
				source,
				factor
			);
		}
	);
}

} // namespace cuda
} // namespace rexlib
