// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../skeletons/core_map/core_map_launcher.hpp"

#include <tuple>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The kernels of translate_half_spectrum_2d, one for every element
 * type of the shift, as @ref core_map_program_builder takes them.
 *
 * The map of an image is its portable::half_spectrum_translation, built
 * once from its shift; a position (row, column) is the frequency
 * (k_x, k_y) = (column, signed_frequency(row, n)), whose factor multiplies
 * the element of the spectrum there. The factor is computed in the type of
 * the shift, from the shift reduced and split in double precision, so no
 * element computes in double precision unless the shift is float64.
 *
 * Each element reads the spectrum at its own position before it writes the
 * result there, and the map reads only the shift, so the result may be the
 * spectrum, element for element.
 */
struct translate_half_spectrum_2d_launchers
{
	/// Nothing: the extent is that of the core of the result.
	using arguments_type = std::tuple<>;

	/// One result; the spectrum and the shift.
	using table_type = core_map_binder_table<arguments_type, 1, 2>;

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
