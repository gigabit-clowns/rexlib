// SPDX-License-Identifier: GPL-3.0-only

#include "launch_core_maps.hpp"

#include "../../hardware/device_table.hpp"
#include "../../hardware/error.hpp"
#include "../../hardware/event.hpp"
#include "../../hardware/launch_context.hpp"
#include "../../logger.hpp"
#include "../../loops/core_map_schedule.hpp"
#include "../../loops/kernel_layout.hpp"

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
void launch_core_maps(
	const core_map_plan &plan,
	const kernel_layout &layout,
	const bound_core_map_launcher<Outputs, Inputs> &launcher,
	span<const std::shared_ptr<const device_table>> tables,
	const std::array<void*, Outputs> &outputs,
	const std::array<const void*, Inputs> &inputs,
	const std::array<device_core, Outputs> &output_cores,
	const std::array<device_core, Inputs> &input_cores,
	const launch_context &context
)
{
	if (!tables.empty())
	{
		int device = 0;
		REXLIB_CUDA_CHECK( cudaGetDevice(&device) );
		for (const auto &table : tables)
		{
			if (table->get_ordinal() != device)
			{
				throw std::invalid_argument(
					"launch_core_maps: The program was built for another "
					"device."
				);
			}
		}
	}

	const auto &walk = plan.get_walk();
	const auto &schedule = plan.get_schedule();
	const auto geometry = make_core_map_geometry(
		schedule,
		layout.get_kernel_element_count(),
		walk.get_count(),
		context.get_profile()
	);
	const auto launch_count = layout.get_launch_count();

	std::vector<std::unique_ptr<event>> uses;
	uses.reserve(tables.size());
	for (const auto &table : tables)
	{
		uses.push_back(table->reserve_use());
	}
	const auto record_uses = [&tables, &context, &uses]
	{
		for (std::size_t i = 0; i < tables.size(); ++i)
		{
			tables[i]->record_use(context.get_stream(), std::move(uses[i]));
		}
	};

	try
	{
		for (std::size_t launch = 0; launch < launch_count; ++launch)
		{
			launcher(
				context.get_stream(),
				geometry,
				layout.template make_flat_layout<Outputs + Inputs>(launch),
				walk,
				schedule,
				outputs,
				inputs,
				output_cores,
				input_cores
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
		catch (const std::exception &exception)
		{
			REXLIB_CUDA_LOG_ERROR(
				"launch_core_maps: The reads of a failed launch could not be "
				"recorded: {}",
				exception.what()
			);
		}
		throw;
	}
	record_uses();
}

} // namespace cuda
} // namespace rexlib
