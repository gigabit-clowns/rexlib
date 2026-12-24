// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_mean_tally.hpp> // editorconfig-checker-disable-line

#include <complex>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Adds the real part of the product of an element of a half spectrum,
 * conjugated, and that of another to the sum of their shell.
 */
struct half_spectrum_cross_power_tally
	: half_spectrum_mean_tally
{
	/**
	 * @brief Add the cross power of two elements to a sum.
	 *
	 * @param sum The sum of the shell so far.
	 * @param multiplicity The number of frequencies the elements stand for.
	 * @param left The element of the first half spectrum.
	 * @param right The element of the second one.
	 * @return double The sum with Re(conj(left) right) in it, computed in
	 * double precision. For two equal elements it is what
	 * half_spectrum_power_tally gives.
	 */
	double operator()(
		double sum,
		double multiplicity,
		const std::complex<double> &left,
		const std::complex<double> &right
	) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "half_spectrum_cross_power_tally.inl"
