// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The coefficients of the phase of the contrast transfer function,
 * for some optics and a sampling of the frequencies.
 *
 * At a frequency of k samples, the phase is
 * defocus_scale D |k|^2 - aberration |k|^4 + amplitude_phase + f, with D
 * the defocus along k and f the phase shift: pi L D s^2 - (pi / 2) Cs L^3
 * s^4 + asin(Q) + f, with L the wavelength, Cs the spherical aberration in
 * angstroms, Q the amplitude contrast and s = |k| / (n p) the spatial
 * frequency for an extent n and a pixel size p.
 *
 * It holds the coefficients and does not derive them: a backend derives
 * them once, on the host, from the optics of its operation.
 */
class ctf_phase_coefficients
{
public:
	/**
	 * @brief Construct the coefficients from their values.
	 *
	 * @param defocus_scale The factor of the defocus and of |k|^2:
	 * pi L / (n p)^2, per angstrom of defocus.
	 * @param aberration The factor of |k|^4: (pi / 2) Cs L^3 / (n p)^4.
	 * @param amplitude_phase The phase the amplitude contrast adds:
	 * asin(Q), in radians.
	 */
	REXLIB_PORTABLE_FUNCTION
	ctf_phase_coefficients(
		double defocus_scale,
		double aberration,
		double amplitude_phase
	) noexcept;

	/**
	 * @brief Get the factor of the defocus and of |k|^2.
	 *
	 * @return double pi L / (n p)^2, per angstrom of defocus.
	 */
	REXLIB_PORTABLE_FUNCTION
	double get_defocus_scale() const noexcept;

	/**
	 * @brief Get the factor of |k|^4.
	 *
	 * @return double (pi / 2) Cs L^3 / (n p)^4.
	 */
	REXLIB_PORTABLE_FUNCTION
	double get_aberration() const noexcept;

	/**
	 * @brief Get the phase the amplitude contrast adds.
	 *
	 * @return double asin(Q), in radians.
	 */
	REXLIB_PORTABLE_FUNCTION
	double get_amplitude_phase() const noexcept;

private:
	double m_defocus_scale;
	double m_aberration;
	double m_amplitude_phase;
};

} // namespace portable
} // namespace rexlib

#include "ctf_phase_coefficients.inl"
