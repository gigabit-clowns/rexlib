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
 * @brief Adds the squared modulus of a complex element to the sum of its
 * shell, times the frequencies it stands for, as the CPU does.
 *
 * The squares are in double precision, which holds those of a complex64
 * element exactly, so fused multiply-adds give the CPU's bits. Those of a
 * complex128 element are multiplied and added with a rounding each, never
 * contracted.
 */
struct half_spectrum_power_tally
	: half_spectrum_mean_tally
{
	__device__ double operator()(
		double sum,
		double multiplicity,
		const device_complex<float> &element
	) const noexcept
	{
		const auto real = static_cast<double>(element.real());
		const auto imag = static_cast<double>(element.imag());
		const auto power = __fma_rn(real, real, __dmul_rn(imag, imag));
		return __fma_rn(multiplicity, power, sum);
	}

	__device__ double operator()(
		double sum,
		double multiplicity,
		const device_complex<double> &element
	) const noexcept
	{
		const auto power = __dadd_rn(
			__dmul_rn(element.real(), element.real()),
			__dmul_rn(element.imag(), element.imag())
		);
		return __dadd_rn(sum, __dmul_rn(multiplicity, power));
	}
};

} // namespace cuda
} // namespace rexlib
