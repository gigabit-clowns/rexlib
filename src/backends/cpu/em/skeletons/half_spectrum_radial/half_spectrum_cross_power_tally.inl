// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_cross_power_tally.hpp"

namespace rexlib
{
namespace cpu
{

inline
double half_spectrum_cross_power_tally::operator()(
	double sum,
	double multiplicity,
	const std::complex<double> &left,
	const std::complex<double> &right
) const noexcept
{
	const auto product =
		left.real() * right.real() + left.imag() * right.imag();
	return sum + multiplicity * product;
}

} // namespace cpu
} // namespace rexlib
