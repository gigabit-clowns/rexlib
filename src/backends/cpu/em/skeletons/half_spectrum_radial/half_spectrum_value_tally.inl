// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_value_tally.hpp"

namespace rexlib
{
namespace cpu
{

inline
double half_spectrum_value_tally::operator()(
	double sum,
	double multiplicity,
	double element
) const noexcept
{
	return sum + multiplicity * element;
}

} // namespace cpu
} // namespace rexlib
