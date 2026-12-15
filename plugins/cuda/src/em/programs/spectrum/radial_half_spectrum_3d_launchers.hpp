// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../skeletons/core_map/core_map_launcher.hpp"

#include <tuple>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The kernels of radial_half_spectrum_3d, one for every element
 * type, as @ref core_map_program_builder takes them.
 *
 * The map of a batch element is where its spectrum and its profile start;
 * a position (plane, row, column) is the frequency
 * (signed_frequency(plane), signed_frequency(row), column), and its element
 * takes the element of the profile at the shell of that frequency, 0
 * beyond the last shell. The half spectrum
 * has the core axes (N, N, N / 2 + 1).
 */
struct radial_half_spectrum_3d_launchers
{
	/// Nothing: the extent is that of the core of the spectrum.
	using arguments_type = std::tuple<>;

	/// The spectrum; the profile.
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
