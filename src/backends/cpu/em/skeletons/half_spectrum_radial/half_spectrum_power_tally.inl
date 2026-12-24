// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_power_tally.hpp"

#include <rexlib/backends/portable/programs/power/abs2_functor.hpp>

namespace rexlib
{
namespace cpu
{

inline
double half_spectrum_power_tally::operator()(
	double sum,
	double multiplicity,
	const std::complex<double> &element
) const noexcept
{
	return sum + multiplicity * portable::abs2_functor()(element);
}

} // namespace cpu
} // namespace rexlib
