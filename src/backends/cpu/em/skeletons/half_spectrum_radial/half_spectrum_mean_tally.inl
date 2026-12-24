// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_mean_tally.hpp"

namespace rexlib
{
namespace cpu
{

inline
double half_spectrum_mean_tally::merge(
	double first,
	double second
) const noexcept
{
	return first + second;
}

inline
double half_spectrum_mean_tally::finalize(
	double sum,
	std::uint64_t count
) const noexcept
{
	return sum / static_cast<double>(count);
}

} // namespace cpu
} // namespace rexlib
