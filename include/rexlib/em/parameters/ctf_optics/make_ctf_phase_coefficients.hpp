// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/portable/em/parameters/ctf_optics/ctf_phase_coefficients.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>

#include <cstddef>

namespace rexlib
{
namespace em
{

/**
 * @brief Derive the coefficients of the phase of the contrast transfer
 * function, for some optics and a sampling of the frequencies.
 *
 * With s = 1 / (n·pixel_size), λ the wavelength and Cs the spherical
 * aberration in angstroms: π·λ·s² for the defocus, (π / 2)·Cs·λ³·s⁴ for
 * the aberration and asin(Q) for the amplitude contrast Q, computed in
 * double precision.
 *
 * @param optics The optics of the microscope.
 * @param pixel_size The size of a pixel, in angstroms.
 * @param extent The number of pixels n along each axis.
 * @return portable::ctf_phase_coefficients The coefficients.
 */
REXLIB_API
portable::ctf_phase_coefficients make_ctf_phase_coefficients(
	const ctf_optics &optics,
	double pixel_size,
	std::size_t extent
) noexcept;

} // namespace em
} // namespace rexlib
