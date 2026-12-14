// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../skeletons/core_map/core_map_launcher.hpp"

#include <tuple>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The kernels of correct_gridding_3d, one for every element type, as
 * @ref core_map_program_builder takes them.
 *
 * The map of a volume is where its result and its elements start; the
 * element at the position (i, j, k) is multiplied by (z[i] y[j]) x[k] in
 * double precision, as on the CPU, with the factors of each axis read from
 * a device table.
 */
struct correct_gridding_3d_launchers
{
	/// The factors along z, y and x, on the device.
	using arguments_type =
		std::tuple<const double*, const double*, const double*>;

	/// One result; the volume.
	using table_type = core_map_binder_table<arguments_type, 1, 1>;

	/**
	 * @brief Get the binders.
	 *
	 * @return const table_type& One binder for every element type, in the
	 * order of numerical_type, null where the type rule does not admit the
	 * type.
	 */
	static const table_type& get() noexcept;
};

} // namespace cuda
} // namespace rexlib
