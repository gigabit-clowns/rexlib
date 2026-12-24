// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include <cstdint>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief What the tallies that give the mean of a shell share: one sum per
 * shell, in double precision, with the CPU's roundings.
 *
 * A tally derives from it and adds how an element enters the sum.
 */
struct half_spectrum_mean_tally
{
	using sum_type = double;

	/// Add the sums of a shell over two parts of a half spectrum.
	__device__ double merge(double first, double second) const noexcept
	{
		return __dadd_rn(first, second);
	}

	/// Get the mean of a shell from its sum and the count of its frequencies.
	__device__ double finalize(double sum, std::uint64_t count) const noexcept
	{
		return __ddiv_rn(sum, static_cast<double>(count));
	}
};

} // namespace cuda
} // namespace rexlib
