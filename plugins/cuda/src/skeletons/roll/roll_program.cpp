// SPDX-License-Identifier: GPL-3.0-only

#include "roll_program.hpp"

#include "../../hardware/caching_allocator/cuda_buffer.hpp"
#include "../../hardware/launch_context.hpp"
#include "../../loops/launch_geometry.hpp"

#include <rexlib/core/hardware/buffer.hpp>

#include <cstddef>
#include <utility>

namespace rexlib
{
namespace cuda
{

roll_program::roll_program(
	std::vector<kernel_layout> blocks,
	copy_launcher launcher
)
	: m_blocks(std::move(blocks))
	, m_launcher(launcher)
{
}

void roll_program::launch(
	span<const std::shared_ptr<buffer>> output_operands,
	span<const std::shared_ptr<const buffer>> input_operands,
	span<const std::shared_ptr<buffer>> /*scratch_operands*/,
	const launch_context &context
) const
{
	void *const output =
		cuda_buffer::cast(*output_operands[0]).get_device_ptr();
	const void *const input =
		cuda_buffer::cast(*input_operands[0]).get_device_ptr();

	for (const auto &block : m_blocks)
	{
		const auto launch_count = block.get_launch_count();
		if (launch_count == 0)
		{
			continue;
		}
		const auto geometry = make_launch_geometry(
			block.get_kernel_element_count(),
			context.get_profile()
		);
		for (std::size_t launch = 0; launch < launch_count; ++launch)
		{
			m_launcher(
				context.get_stream(),
				geometry,
				block.make_flat_layout<2>(launch),
				output,
				input
			);
		}
	}
}

} // namespace cuda
} // namespace rexlib
