// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstdint>

namespace rexlib
{
namespace cpu
{

/**
 * @brief What the tallies that give the mean of a shell share: one sum per
 * shell, in double precision.
 *
 * A tally derives from it and adds how an element enters the sum.
 */
struct half_spectrum_mean_tally
{
	using sum_type = double;

	/**
	 * @brief Add the sums of a shell over two parts of a half spectrum.
	 *
	 * @param first The sum over the first part.
	 * @param second The sum over the second part.
	 * @return double The sum over both.
	 */
	double merge(double first, double second) const noexcept;

	/**
	 * @brief Get the mean of a shell.
	 *
	 * @param sum The sum of the shell.
	 * @param count The number of frequencies of the shell.
	 * @return double The mean.
	 */
	double finalize(double sum, std::uint64_t count) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "half_spectrum_mean_tally.inl"
