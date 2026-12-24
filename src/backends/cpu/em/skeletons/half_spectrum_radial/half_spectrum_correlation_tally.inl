// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_correlation_tally.hpp"

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_cross_power_tally.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_power_tally.hpp> // editorconfig-checker-disable-line

#include <cmath>
#include <limits>

namespace rexlib
{
namespace cpu
{

inline
half_spectrum_correlation_tally::sum_type
half_spectrum_correlation_tally::operator()(
	const sum_type &sums,
	double multiplicity,
	const std::complex<double> &left,
	const std::complex<double> &right
) const noexcept
{
	const half_spectrum_cross_power_tally cross_power{};
	const half_spectrum_power_tally power{};
	return {{
		cross_power(sums[0], multiplicity, left, right),
		power(sums[1], multiplicity, left),
		power(sums[2], multiplicity, right)
	}};
}

inline
half_spectrum_correlation_tally::sum_type
half_spectrum_correlation_tally::merge(
	const sum_type &first,
	const sum_type &second
) const noexcept
{
	return {{
		first[0] + second[0],
		first[1] + second[1],
		first[2] + second[2]
	}};
}

inline
double half_spectrum_correlation_tally::finalize(
	const sum_type &sums,
	std::uint64_t /*count*/
) const noexcept
{
	if (sums[1] == 0.0 || sums[2] == 0.0)
	{
		return 0.0;
	}
	if (!std::isfinite(sums[1]) || !std::isfinite(sums[2]))
	{
		return std::numeric_limits<double>::quiet_NaN();
	}

	const auto correlation =
		sums[0] / (std::sqrt(sums[1]) * std::sqrt(sums[2]));
	if (correlation > 1.0)
	{
		return 1.0;
	}
	if (correlation < -1.0)
	{
		return -1.0;
	}
	return correlation;
}

} // namespace cpu
} // namespace rexlib
