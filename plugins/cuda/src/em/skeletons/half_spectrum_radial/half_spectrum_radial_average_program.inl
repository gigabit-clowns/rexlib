// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_radial_average_program.hpp"

#include "../../../config.hpp"
#include "../../../hardware/caching_allocator/cuda_buffer.hpp"
#include "../../../hardware/launch_context.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>

#include <algorithm>
#include <cstdint>
#include <utility>

namespace rexlib
{
namespace cuda
{

inline
half_spectrum_radial_average_program::half_spectrum_radial_average_program(
	half_spectrum_radial_average_plan plan,
	half_spectrum_radial_average_launcher launcher
)
	: m_plan(std::move(plan))
	, m_launcher(launcher)
{
	const auto size = m_plan.get_scratch_size();
	if (size != 0)
	{
		m_scratch_requirements.emplace_back(
			size,
			std::max<std::size_t>(
				alignof(half_spectrum_shell_partial),
				REXLIB_CUDA_COALESCE_ALIGN_BYTES
			),
			memory_resource_affinity::device
		);
	}
}

inline
span<const program_scratch_requirement>
half_spectrum_radial_average_program::get_scratch_requirements() const
{
	return make_span(m_scratch_requirements);
}

inline
void half_spectrum_radial_average_program::launch(
	span<const std::shared_ptr<buffer>> output_operands,
	span<const std::shared_ptr<const buffer>> input_operands,
	span<const std::shared_ptr<buffer>> scratch_operands,
	const launch_context &context
) const
{
	void *const average =
		cuda_buffer::cast(*output_operands[0]).get_device_ptr();
	const void *const spectrum =
		cuda_buffer::cast(*input_operands[0]).get_device_ptr();
	void *const partials = m_scratch_requirements.empty()
		? nullptr
		: cuda_buffer::cast(*scratch_operands[0]).get_device_ptr();

	const auto &layout = m_plan.get_batched_core_plan().get_layout();
	const auto &geometry = m_plan.get_geometry();
	const auto batch_count = layout.get_kernel_element_count();
	const std::uint64_t shell_count = geometry.frequencies.get_shell_count();
	const auto slab_count = geometry.slabs.get_slab_count();
	const auto &profile = context.get_profile();
	const auto stream = context.get_stream();
	const auto launch_count = layout.get_launch_count();
	for (std::size_t launch = 0; launch < launch_count; ++launch)
	{
		const auto flat = layout.template make_flat_layout<2>(launch);
		const auto group_size = m_plan.get_group_size();
		for (std::uint64_t first = 0; first < batch_count; first += group_size)
		{
			const auto count = std::min(group_size, batch_count - first);
			m_launcher.sum_slabs(
				stream,
				make_launch_geometry(count * slab_count * shell_count, profile),
				flat,
				geometry,
				first,
				count,
				partials,
				spectrum
			);
			m_launcher.fold_slabs(
				stream,
				make_launch_geometry(count * shell_count, profile),
				flat,
				geometry,
				first,
				count,
				average,
				partials
			);
		}
	}
}

} // namespace cuda
} // namespace rexlib
