// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/portable/em/parameters/ctf_optics/ctf_phase_coefficients.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/parameters/ctf_optics.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Derive the coefficients of the phase of the contrast transfer
 * function, for some optics and a sampling of the frequencies.
 *
 * @param optics The optics of the microscope.
 * @param pixel_size The size of a pixel, in angstroms.
 * @param extent The number of pixels n along each axis.
 * @return portable::ctf_phase_coefficients The coefficients.
 */
portable::ctf_phase_coefficients make_ctf_phase_coefficients(
	const em::ctf_optics &optics,
	double pixel_size,
	std::size_t extent
) noexcept;

} // namespace cpu
} // namespace rexlib
