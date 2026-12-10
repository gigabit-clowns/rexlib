// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/portable/em/parameters/ctf_optics/ctf_phase_coefficients.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/parameters/ctf_optics.hpp>

#include <cmath>
#include <cstddef>

#include <boost/math/constants/constants.hpp>

namespace rexlib
{
namespace test
{

/**
 * @brief The coefficients of some optics and sampling, from the formulas
 * of the contract of portable::ctf_phase_coefficients.
 *
 * Portable code does not derive them, so its tests do, apart from any
 * backend.
 *
 * @param optics The optics of the microscope.
 * @param pixel_size The size of a pixel, in angstroms.
 * @param extent The number of pixels along each axis.
 * @return portable::ctf_phase_coefficients The coefficients.
 */
inline
portable::ctf_phase_coefficients reference_ctf_phase_coefficients(
	const em::ctf_optics &optics,
	double pixel_size,
	std::size_t extent
)
{
	using boost::math::double_constants::pi;

	const auto wavelength = optics.get_wavelength();
	const auto aberration = optics.get_spherical_aberration() * 1e7;
	const auto scale = 1.0 / (static_cast<double>(extent) * pixel_size);
	return portable::ctf_phase_coefficients(
		pi * wavelength * scale * scale,
		0.5 * pi * aberration * std::pow(wavelength, 3) * std::pow(scale, 4),
		std::asin(optics.get_amplitude_contrast())
	);
}

} // namespace test
} // namespace rexlib
