// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp> // editorconfig-checker-disable-line

#include <cmath>

#include <boost/math/constants/constants.hpp>

namespace rexlib
{
namespace cpu
{

portable::ctf_phase_coefficients make_ctf_phase_coefficients(
	const em::ctf_optics &optics,
	double pixel_size,
	std::size_t extent
) noexcept
{
	using boost::math::double_constants::pi;

	const auto angstroms_per_millimetre = 1e7;
	const auto wavelength = optics.get_wavelength();
	const auto aberration =
		optics.get_spherical_aberration() * angstroms_per_millimetre;
	const auto frequency_scale =
		1.0 / (static_cast<double>(extent) * pixel_size);
	const auto squared_scale = frequency_scale * frequency_scale;

	return portable::ctf_phase_coefficients(
		pi * wavelength * squared_scale,
		0.5 * pi * aberration * wavelength * wavelength *
			wavelength * squared_scale * squared_scale,
		std::asin(optics.get_amplitude_contrast())
	);
}

} // namespace cpu
} // namespace rexlib
