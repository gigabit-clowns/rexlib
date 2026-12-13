// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/reconstruction/correct_gridding_3d_operation.hpp>

#include "correct_gridding_3d_map_kernel.hpp"

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/em/parameters/gridding_window/gridding_window_transform.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_operand_cores.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/skeletons/batched_core/core_map_kernel_factory.hpp>

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/meta/type_list.hpp>

#include <array>
#include <cstddef>
#include <tuple>
#include <vector>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief Makes the map of every volume from the factors of its axes.
 */
class correct_gridding_3d_kernel
{
public:
	correct_gridding_3d_kernel(
		const gridding_window_transform &transform,
		const operand_core &core,
		std::size_t grid_extent
	)
	{
		const auto grid = static_cast<double>(grid_extent);
		for (std::size_t axis = 0; axis < 3; ++axis)
		{
			const auto extent = core.get_extent(axis);
			const std::size_t origin = extent / 2;
			auto &factors = m_factors[axis];
			factors.resize(extent);
			for (std::size_t i = 0; i < extent; ++i)
			{
				const auto offset =
					static_cast<double>(i) - static_cast<double>(origin);
				factors[i] = transform.evaluate(offset / grid);
			}
		}
	}

	template <typename T>
	correct_gridding_3d_map_kernel<T> make_map(
		const std::tuple<const T*>& /*inputs*/
	) const noexcept
	{
		const std::array<const double*, 3> factors = {{
			m_factors[0].data(),
			m_factors[1].data(),
			m_factors[2].data()
		}};
		return correct_gridding_3d_map_kernel<T>(factors);
	}

private:
	std::array<std::vector<double>, 3> m_factors;
};

struct correct_gridding_3d_kernel_factory
{
	template <typename... Outs, typename... Ins>
	correct_gridding_3d_kernel operator()(
		const em::correct_gridding_3d_operation &operation,
		type_list<Outs...>,
		type_list<Ins...>,
		const batched_core_layout_plan &plan
	) const
	{
		return correct_gridding_3d_kernel(
			gridding_window_transform(operation.get_window()),
			get_output_core(plan, 0),
			operation.get_grid_extent()
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	correct_gridding_3d,
	batched_core_program_builder<
		em::correct_gridding_3d_operation,
		core_map_kernel_factory<
			correct_gridding_3d_kernel_factory,
			multidimensional_index_tag
		>,
		rule_always_supported,
		multidimensional_index_tag
	>
);

} // namespace cpu
} // namespace rexlib
