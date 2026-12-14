// SPDX-License-Identifier: GPL-3.0-only

#include "radial_half_spectrum_2d_launchers.hpp"
#include "radial_half_spectrum_core_map.hpp"

#include "../../../skeletons/core_map/core_map_binders.hpp"

#include <rexlib/em/ops/spectrum/radial_half_spectrum_2d_operation.hpp>

namespace rexlib
{
namespace cuda
{

const radial_half_spectrum_2d_launchers::table_type&
radial_half_spectrum_2d_launchers::get() noexcept
{
	static constexpr table_type table = make_core_map_binder_table<
		em::radial_half_spectrum_2d_operation::type_rule_type,
		radial_half_spectrum_core_map<2>::type,
		arguments_type
	>();
	return table;
}

} // namespace cuda
} // namespace rexlib
