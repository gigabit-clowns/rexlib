// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace cpu
{

/**
 * @brief Adds the value of an element of a half spectrum to the sum of its
 * shell.
 */
struct half_spectrum_value_tally
{
	/**
	 * @brief Add an element to a sum.
	 *
	 * @param sum The sum of the shell so far.
	 * @param multiplicity The number of frequencies the element stands for.
	 * @param element The element.
	 * @return double The sum with the element in it.
	 */
	double operator()(
		double sum,
		double multiplicity,
		double element
	) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "half_spectrum_value_tally.inl"
