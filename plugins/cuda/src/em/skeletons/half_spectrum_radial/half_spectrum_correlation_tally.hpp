// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "half_spectrum_cross_power_tally.hpp"
#include "half_spectrum_power_tally.hpp"
#include "half_spectrum_radial_average_launchers.hpp"

#include <array>
#include <cstdint>
#include <limits>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Adds two complex elements of two half spectra to the three sums
 * the correlation of their shell is made of, as the CPU does.
 */
struct half_spectrum_correlation_tally
{
	/// The sum of the cross power, that of the power of the first half
	/// spectrum and that of the second.
	using sum_type = std::array<double, 3>;

	template <typename Element>
	__device__ sum_type operator()(
		const sum_type &sums,
		double multiplicity,
		const Element &left,
		const Element &right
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

	/// Add the sums of a shell over two parts of the half spectra.
	__device__ sum_type merge(
		const sum_type &first,
		const sum_type &second
	) const noexcept
	{
		return {{
			__dadd_rn(first[0], second[0]),
			__dadd_rn(first[1], second[1]),
			__dadd_rn(first[2], second[2])
		}};
	}

	/// Get the correlation of a shell, between -1 and 1: 0 where the sum of
	/// either power is 0, and otherwise NaN where one is not finite.
	__device__ double finalize(
		const sum_type &sums,
		std::uint64_t /*count*/
	) const noexcept
	{
		if (sums[1] == 0.0 || sums[2] == 0.0)
		{
			return 0.0;
		}

		constexpr auto infinity = std::numeric_limits<double>::infinity();
		if (!(sums[1] < infinity && sums[2] < infinity))
		{
			return std::numeric_limits<double>::quiet_NaN();
		}

		const auto correlation = __ddiv_rn(
			sums[0],
			__dmul_rn(__dsqrt_rn(sums[1]), __dsqrt_rn(sums[2]))
		);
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
};

} // namespace cuda
} // namespace rexlib
