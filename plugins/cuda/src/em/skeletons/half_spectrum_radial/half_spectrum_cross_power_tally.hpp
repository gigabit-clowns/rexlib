// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "half_spectrum_mean_tally.hpp"
#include "half_spectrum_radial_average_launchers.hpp"

#include "../../../numerical/element_types.hpp"

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Adds the real part of the product of a complex element, conjugated,
 * and that of another half spectrum to the sum of their shell, times the
 * frequencies they stand for, as the CPU does.
 *
 * The products are in double precision, which holds those of the parts of
 * complex64 elements exactly, so fused multiply-adds give the CPU's bits.
 * Those of complex128 elements are multiplied and added with a rounding
 * each, never contracted.
 */
struct half_spectrum_cross_power_tally
	: half_spectrum_mean_tally
{
	__device__ double operator()(
		double sum,
		double multiplicity,
		const device_complex<float> &left,
		const device_complex<float> &right
	) const noexcept
	{
		const auto power = __fma_rn(
			static_cast<double>(left.real()),
			static_cast<double>(right.real()),
			__dmul_rn(
				static_cast<double>(left.imag()),
				static_cast<double>(right.imag())
			)
		);
		return __fma_rn(multiplicity, power, sum);
	}

	__device__ double operator()(
		double sum,
		double multiplicity,
		const device_complex<double> &left,
		const device_complex<double> &right
	) const noexcept
	{
		const auto power = __dadd_rn(
			__dmul_rn(left.real(), right.real()),
			__dmul_rn(left.imag(), right.imag())
		);
		return __dadd_rn(sum, __dmul_rn(multiplicity, power));
	}
};

} // namespace cuda
} // namespace rexlib
