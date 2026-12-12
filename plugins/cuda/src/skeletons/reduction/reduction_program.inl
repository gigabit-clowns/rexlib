// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_program.hpp"
#include "reduction_passes.hpp"

#include "../../config.hpp"
#include "../../hardware/caching_allocator/cuda_buffer.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>

#include <algorithm>
#include <array>
#include <utility>

namespace rexlib
{
namespace cuda
{

template <std::size_t Inputs, std::size_t Counters>
inline
reduction_program<Inputs, Counters>::reduction_program(
	reduction_plan plan,
	reduction_launcher<Inputs, Counters> launcher
)
	: m_plan(std::move(plan))
	, m_launcher(launcher)
{
	const auto size =
		m_plan.get_scratch_slot_count() * m_launcher.accumulator_size;
	if (size != 0)
	{
		m_scratch_requirements.emplace_back(
			size,
			std::max<std::size_t>(
				m_launcher.accumulator_alignment,
				REXLIB_CUDA_COALESCE_ALIGN_BYTES
			),
			memory_resource_affinity::device
		);
	}
}

template <std::size_t Inputs, std::size_t Counters>
inline
span<const program_scratch_requirement>
reduction_program<Inputs, Counters>::get_scratch_requirements() const
{
	return make_span(m_scratch_requirements);
}

template <std::size_t Inputs, std::size_t Counters>
inline
void reduction_program<Inputs, Counters>::launch(
	span<const std::shared_ptr<buffer>> output_operands,
	span<const std::shared_ptr<const buffer>> input_operands,
	span<const std::shared_ptr<buffer>> scratch_operands,
	const launch_context &context
) const
{
	void *const output =
		cuda_buffer::cast(*output_operands[0]).get_device_ptr();
	std::array<const void*, Inputs> inputs = {};
	for (std::size_t i = 0; i < Inputs; ++i)
	{
		inputs[i] = cuda_buffer::cast(*input_operands[i]).get_device_ptr();
	}
	void *const scratch = m_scratch_requirements.empty()
		? nullptr
		: cuda_buffer::cast(*scratch_operands[0]).get_device_ptr();

	run_reduction_passes(
		m_plan,
		m_launcher,
		output,
		inputs,
		scratch,
		context
	);
}

} // namespace cuda
} // namespace rexlib
