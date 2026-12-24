// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../skeletons/core_map/core_map_launcher.hpp"

#include <tuple>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The kernels of resize_half_spectrum_3d, one for every element
 * type, as @ref core_map_program_builder takes them.
 *
 * The map of a volume is where its result and its spectrum start; a
 * position (plane, row, column) of the result takes the element of the
 * spectrum at portable::get_resized_source_row of the plane and of the row
 * and the same column when the spectrum holds the three, and zero
 * otherwise. Elements are copied as they are
 * stored, so the result is exact.
 */
struct resize_half_spectrum_3d_launchers
{
	/// Nothing: the extents are those of the cores.
	using arguments_type = std::tuple<>;

	/// One result; the spectrum.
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
