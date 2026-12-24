// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <array>
#include <complex>
#include <cstdint>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Adds two elements of two half spectra to the three sums of their
 * shell that its correlation is made of.
 */
struct half_spectrum_correlation_tally
{
	/**
	 * @brief The sums of a shell: that of the cross power, that of the power
	 * of the first half spectrum and that of the second.
	 */
	using sum_type = std::array<double, 3>;

	/**
	 * @brief Add two elements to the sums of their shell.
	 *
	 * @param sums The sums of the shell so far.
	 * @param multiplicity The number of frequencies the elements stand for.
	 * @param left The element of the first half spectrum.
	 * @param right The element of the second one.
	 * @return sum_type The sums with the elements in them, each as
	 * half_spectrum_cross_power_tally and half_spectrum_power_tally give it.
	 */
	sum_type operator()(
		const sum_type &sums,
		double multiplicity,
		const std::complex<double> &left,
		const std::complex<double> &right
	) const noexcept;

	/**
	 * @brief Add the sums of a shell over two parts of the half spectra.
	 *
	 * @param first The sums over the first part.
	 * @param second The sums over the second part.
	 * @return sum_type The sums over both.
	 */
	sum_type merge(
		const sum_type &first,
		const sum_type &second
	) const noexcept;

	/**
	 * @brief Get the correlation of a shell.
	 *
	 * @param sums The sums of the shell.
	 * @param count The number of frequencies of the shell. Not read.
	 * @return double The sum of the cross power over the square root of the
	 * product of those of the powers, between -1 and 1. 0 where the sum of
	 * either power is 0, and otherwise NaN where one is not finite.
	 */
	double finalize(const sum_type &sums, std::uint64_t count) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "half_spectrum_correlation_tally.inl"
