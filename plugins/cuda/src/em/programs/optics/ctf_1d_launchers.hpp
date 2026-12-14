// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../skeletons/core_map/core_map_launcher.hpp"

#include <rexlib/backends/portable/em/parameters/ctf_optics/ctf_phase_coefficients.hpp> // editorconfig-checker-disable-line

#include <tuple>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The kernels of ctf_1d, one for every element type, as
 * @ref core_map_program_builder takes them.
 *
 * The map of a signal is its portable::contrast_transfer_function_1d, built
 * once from its two parameters as the CPU builds it; a position is the
 * frequency k.
 */
struct ctf_1d_launchers
{
	/// The coefficients of the phase.
	using arguments_type = std::tuple<portable::ctf_phase_coefficients>;

	/// One result; the parameters.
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
