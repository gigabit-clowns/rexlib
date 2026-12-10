// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_phase_coefficients.hpp"

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION inline
ctf_phase_coefficients::ctf_phase_coefficients(
	double defocus_scale,
	double aberration,
	double amplitude_phase
) noexcept
	: m_defocus_scale(defocus_scale)
	, m_aberration(aberration)
	, m_amplitude_phase(amplitude_phase)
{
}

REXLIB_PORTABLE_FUNCTION inline
double ctf_phase_coefficients::get_defocus_scale() const noexcept
{
	return m_defocus_scale;
}

REXLIB_PORTABLE_FUNCTION inline
double ctf_phase_coefficients::get_aberration() const noexcept
{
	return m_aberration;
}

REXLIB_PORTABLE_FUNCTION inline
double ctf_phase_coefficients::get_amplitude_phase() const noexcept
{
	return m_amplitude_phase;
}

} // namespace portable
} // namespace rexlib
