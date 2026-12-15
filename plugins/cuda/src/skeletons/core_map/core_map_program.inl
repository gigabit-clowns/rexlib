// SPDX-License-Identifier: GPL-3.0-only

#include "core_map_program.hpp"

#include "../../hardware/caching_allocator/cuda_buffer.hpp"
#include "../../hardware/device_table.hpp"
#include "../../hardware/error.hpp"
#include "../../hardware/event.hpp"
#include "../../hardware/launch_context.hpp"
#include "../../logger.hpp"
#include "../../loops/core_map_schedule.hpp"

#include <array>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cuda
{

template <std::size_t Outputs, std::size_t Inputs>
inline
core_map_program<Outputs, Inputs>::core_map_program(
	core_map_plan plan,
	launcher_type launcher,
	std::vector<std::shared_ptr<const device_table>> tables
)
	: m_plan(std::move(plan))
	, m_launcher(std::move(launcher))
	, m_tables(std::move(tables))
	, m_output_cores()
	, m_input_cores()
{
	const auto &cores = m_plan.get_batched_core_plan();
	for (std::size_t output = 0; output < Outputs; ++output)
	{
		m_output_cores[output] = cores.get_output_core(output);
	}
	for (std::size_t input = 0; input < Inputs; ++input)
	{
		m_input_cores[input] = cores.get_input_core(input);
	}
}

template <std::size_t Outputs, std::size_t Inputs>
inline
void core_map_program<Outputs, Inputs>::launch(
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

	if (!m_tables.empty())
	{
		int device = 0;
		REXLIB_CUDA_CHECK( cudaGetDevice(&device) );
		for (const auto &table : m_tables)
		{
			if (table->get_ordinal() != device)
			{
				throw std::invalid_argument(
					"core_map_program::launch: The program was built for "
					"another device."
				);
			}
		}
	}

	const auto &layout = m_plan.get_batched_core_plan().get_layout();
	const auto &walk = m_plan.get_walk();
	const auto &schedule = m_plan.get_schedule();
	const auto geometry = make_core_map_geometry(
		schedule,
		layout.get_kernel_element_count(),
		walk.get_count(),
		context.get_profile()
	);
	const auto launch_count = layout.get_launch_count();

	std::vector<std::unique_ptr<event>> uses;
	uses.reserve(m_tables.size());
	for (const auto &table : m_tables)
	{
		uses.push_back(table->reserve_use());
	}
	const auto record_uses = [this, &context, &uses]
	{
		for (std::size_t i = 0; i < m_tables.size(); ++i)
		{
			m_tables[i]->record_use(context.get_stream(), std::move(uses[i]));
		}
	};

	try
	{
		for (std::size_t launch = 0; launch < launch_count; ++launch)
		{
			m_launcher(
				context.get_stream(),
				geometry,
				layout.template make_flat_layout<Outputs + Inputs>(launch),
				walk,
				schedule,
				outputs,
				inputs,
				m_output_cores,
				m_input_cores
			);
		}
	}
	catch (...)
	{
		// The launches issued before the failure read the tables too.
		try
		{
			record_uses();
		}
		catch (...)
		{
			REXLIB_CUDA_LOG_ERROR(
				"core_map_program::launch: The reads of a failed launch could "
				"not be recorded."
			);
		}
		throw;
	}
	record_uses();
}

} // namespace cuda
} // namespace rexlib
