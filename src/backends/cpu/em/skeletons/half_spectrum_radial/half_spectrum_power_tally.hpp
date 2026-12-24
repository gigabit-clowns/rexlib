// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_mean_tally.hpp> // editorconfig-checker-disable-line

#include <complex>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Adds the squared modulus of an element of a half spectrum to the
 * sum of its shell.
 */
struct half_spectrum_power_tally
	: half_spectrum_mean_tally
{
	/**
	 * @brief Add the squared modulus of an element to a sum.
	 *
	 * @param sum The sum of the shell so far.
	 * @param multiplicity The number of frequencies the element stands for.
	 * @param element The element. Its modulus is squared in double
	 * precision, whatever it is stored as.
	 * @return double The sum with the element in it.
	 */
	double operator()(
		double sum,
		double multiplicity,
		const std::complex<double> &element
	) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "half_spectrum_power_tally.inl"
