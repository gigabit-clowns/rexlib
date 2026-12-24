// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "half_spectrum_mean_tally.hpp"
#include "half_spectrum_radial_average_launchers.hpp"

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Adds the value of a real element to the sum of its shell, times
 * the frequencies it stands for, as the CPU does.
 *
 * A float32 element is added by a fused multiply-add in double precision;
 * a float64 element is multiplied and added with a rounding each, never
 * contracted.
 */
struct half_spectrum_value_tally
	: half_spectrum_mean_tally
{
	__device__ double operator()(
		double sum,
		double multiplicity,
		float element
	) const noexcept
	{
		return __fma_rn(multiplicity, static_cast<double>(element), sum);
	}

	__device__ double operator()(
		double sum,
		double multiplicity,
		double element
	) const noexcept
	{
		return __dadd_rn(sum, __dmul_rn(multiplicity, element));
	}
};

} // namespace cuda
} // namespace rexlib
