// SPDX-License-Identifier: GPL-3.0-only

#include "reduce_map_program.hpp"

#include "../reduction/reduction_passes.hpp"

#include "../../config.hpp"
#include "../../hardware/caching_allocator/cuda_buffer.hpp"
#include "../../hardware/launch_context.hpp"
#include "../../loops/launch_geometry.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>

#include <algorithm>
#include <array>
#include <utility>

namespace rexlib
{
namespace cuda
{

template <std::size_t Outputs, std::size_t Inputs>
inline
reduce_map_program<Outputs, Inputs>::reduce_map_program(
	reduce_map_plan plan,
	reduce_map_launcher<Outputs, Inputs> launcher
)
	: m_plan(std::move(plan))
	, m_launcher(launcher)
{
	if (m_plan.get_block_count() == 0)
	{
		return;
	}

	m_scratch_requirements.emplace_back(
		m_plan.get_block_count() * m_launcher.statistics_size,
		std::max<std::size_t>(
			m_launcher.statistics_alignment,
			REXLIB_CUDA_COALESCE_ALIGN_BYTES
		),
		memory_resource_affinity::device
	);

	const auto accumulators_size =
		m_plan.get_reduction_plan().get_scratch_slot_count() *
		m_launcher.reduction.accumulator_size;
	if (accumulators_size != 0)
	{
		m_scratch_requirements.emplace_back(
			accumulators_size,
			std::max<std::size_t>(
				m_launcher.reduction.accumulator_alignment,
				REXLIB_CUDA_COALESCE_ALIGN_BYTES
			),
			memory_resource_affinity::device
		);
	}
}

template <std::size_t Outputs, std::size_t Inputs>
inline
span<const program_scratch_requirement>
reduce_map_program<Outputs, Inputs>::get_scratch_requirements() const
{
	return make_span(m_scratch_requirements);
}

template <std::size_t Outputs, std::size_t Inputs>
inline
void reduce_map_program<Outputs, Inputs>::launch(
	span<const std::shared_ptr<buffer>> output_operands,
	span<const std::shared_ptr<const buffer>> input_operands,
	span<const std::shared_ptr<buffer>> scratch_operands,
	const launch_context &context
) const
{
	if (m_scratch_requirements.empty())
	{
		return;
	}

	std::array<const void*, Inputs> inputs = {};
	for (std::size_t i = 0; i < Inputs; ++i)
	{
		inputs[i] = cuda_buffer::cast(*input_operands[i]).get_device_ptr();
	}
	void *const statistics =
		cuda_buffer::cast(*scratch_operands[0]).get_device_ptr();
	void *const accumulators = m_scratch_requirements.size() < 2
		? nullptr
		: cuda_buffer::cast(*scratch_operands[1]).get_device_ptr();

	run_reduction_passes(
		m_plan.get_reduction_plan(),
		m_launcher.reduction,
		statistics,
		inputs,
		accumulators,
		context
	);
	map(output_operands, input_operands, statistics, context);
}

template <std::size_t Outputs, std::size_t Inputs>
inline
void reduce_map_program<Outputs, Inputs>::map(
	span<const std::shared_ptr<buffer>> output_operands,
	span<const std::shared_ptr<const buffer>> input_operands,
	const void *statistics,
	const launch_context &context
) const
{
	std::array<void*, Outputs> outputs = {};
	for (std::size_t i = 0; i < Outputs; ++i)
	{
		outputs[i] = cuda_buffer::cast(*output_operands[i]).get_device_ptr();
	}
	std::array<const void*, Inputs + 1> inputs = {};
	for (std::size_t i = 0; i < Inputs; ++i)
	{
		inputs[i] = cuda_buffer::cast(*input_operands[i]).get_device_ptr();
	}
	inputs[Inputs] = statistics;

	const auto &layout = m_plan.get_map_layout();
	const auto geometry = make_launch_geometry(
		layout.get_kernel_element_count(),
		context.get_profile()
	);
	for (std::size_t launch = 0; launch < layout.get_launch_count(); ++launch)
	{
		m_launcher.map(
			context.get_stream(),
			geometry,
			layout.template make_flat_layout<Outputs + Inputs + 1>(launch),
			outputs,
			inputs
		);
	}
}

} // namespace cuda
} // namespace rexlib
