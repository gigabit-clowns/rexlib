// SPDX-License-Identifier: GPL-3.0-only

#include "correct_gridding_3d_launchers.hpp"
#include "gridding_correction_factors_key.hpp"

#include "../../../dispatch/find_device_table.hpp"
#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../../skeletons/core_map/core_map_build_context.hpp"
#include "../../../skeletons/core_map/core_map_plan.hpp"
#include "../../../skeletons/core_map/core_map_program_builder.hpp"

#include <rexlib/em/ops/reconstruction/correct_gridding_3d_operation.hpp>
#include <rexlib/em/parameters/gridding_window/make_gridding_correction_factors.hpp> // editorconfig-checker-disable-line

#include <array>
#include <cstddef>
#include <memory>
#include <tuple>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Puts the factors of every axis of the volumes on the device.
struct correct_gridding_3d_arguments
{
	correct_gridding_3d_launchers::arguments_type operator()(
		const em::correct_gridding_3d_operation &operation,
		core_map_build_context &context
	) const
	{
		const auto &core =
			context.get_plan().get_batched_core_plan().get_output_core(0);
		const auto ordinal = context.get_ordinal();
		const auto &window = operation.get_window();
		const auto grid_extent = operation.get_grid_extent();

		std::array<const double*, 3> factors = {};
		for (std::size_t axis = 0; axis < factors.size(); ++axis)
		{
			const auto extent = static_cast<std::size_t>(core.get_extent(axis));
			const auto table = find_device_table<double>(
				context.get_cache(),
				std::make_unique<gridding_correction_factors_key>(
					ordinal,
					window,
					grid_extent,
					extent
				),
				ordinal,
				[&window, grid_extent, extent]
				{
					return em::make_gridding_correction_factors(
						window,
						grid_extent,
						extent
					);
				}
			);
			factors[axis] = static_cast<const double*>(context.hold(table));
		}

		return std::make_tuple(factors[0], factors[1], factors[2]);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	correct_gridding_3d,
	core_map_program_builder<
		em::correct_gridding_3d_operation,
		correct_gridding_3d_launchers,
		correct_gridding_3d_arguments
	>
);

} // namespace cuda
} // namespace rexlib
