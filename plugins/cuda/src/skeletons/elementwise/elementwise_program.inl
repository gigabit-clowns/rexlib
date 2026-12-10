// SPDX-License-Identifier: GPL-3.0-only

#include "elementwise_program.hpp"

#include "../../hardware/caching_allocator/cuda_buffer.hpp"
#include "../../hardware/launch_context.hpp"
#include "../../loops/launch_geometry.hpp"

#include <array>
#include <utility>

namespace rexlib
{
namespace cuda
{

template <std::size_t Outputs, std::size_t Inputs, std::size_t Indices>
inline
elementwise_program<Outputs, Inputs, Indices>::elementwise_program(
	kernel_layout layout,
	launcher_type launcher
)
	: m_layout(std::move(layout))
	, m_launcher(std::move(launcher))
{
}

template <std::size_t Outputs, std::size_t Inputs, std::size_t Indices>
inline
void elementwise_program<Outputs, Inputs, Indices>::launch(
	span<const std::shared_ptr<buffer>> output_operands,
	span<const std::shared_ptr<const buffer>> input_operands,
	span<const std::shared_ptr<buffer>> /*scratch_operands*/,
	const launch_context &context
) const
{
	std::array<void*, Outputs> outputs = {};
	for (std::size_t i = 0; i < Outputs; ++i)
	{
		outputs[i] = cuda_buffer::cast(*output_operands[i]).get_device_ptr();
	}
	std::array<const void*, Inputs> inputs = {};
	for (std::size_t i = 0; i < Inputs; ++i)
	{
		inputs[i] = cuda_buffer::cast(*input_operands[i]).get_device_ptr();
	}

	const auto geometry = make_launch_geometry(
		m_layout.get_kernel_element_count(),
		context.get_profile()
	);
	const auto launch_count = m_layout.get_launch_count();
	for (std::size_t launch = 0; launch < launch_count; ++launch)
	{
		m_launcher(
			context.get_stream(),
			geometry,
			m_layout.template make_flat_layout<Outputs + Inputs + Indices>(
				launch
			),
			outputs,
			inputs
		);
	}
}

} // namespace cuda
} // namespace rexlib
