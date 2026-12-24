// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <complex>
#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Fill the phase factors of a shift along one axis of a spectrum.
 *
 * The entry j receives exp(2 pi i f_j shift / extent), where f_j is the
 * frequency of the index j: j up to extent / 2, rounded down, and
 * j - extent beyond. The first count entries are filled, so a half axis
 * fills extent / 2 + 1 of them and a full axis fills extent.
 *
 * The phase is reduced to a fraction of a turn before it rounds, as
 * portable::half_spectrum_translation computes it, so a shift of any size
 * costs no accuracy, and the factors are computed in double precision
 * whatever T is. A factor depends on its frequency alone, not on how many are
 * filled.
 *
 * @tparam T The real type of the factors.
 * @param sincos Evaluates the sine and the cosine.
 * @param out Receives the factors.
 * @param count The number of factors.
 * @param extent The number of samples of the axis.
 * @param shift The shift, in samples.
 */
template <typename T>
void fill_axis_phase(
	sincos_run_function<double> sincos,
	std::complex<T> *out,
	std::size_t count,
	std::size_t extent,
	double shift
) noexcept;

} // namespace cpu
} // namespace rexlib

#include "axis_phase.inl"
