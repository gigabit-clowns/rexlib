// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Fill the radial weights of a run of samples of a row of a slice.
 *
 * The sample at the frequency (k_x, k_y) takes the weight of its shell:
 * |k| rounded to the nearest integer, with halves up. A sample whose shell
 * is beyond the last one takes 0.
 *
 * @tparam T The type of the weights.
 * @param radial The weight of the shell 0.
 * @param radial_stride The distance between the weights of two shells, in
 * elements.
 * @param last_shell The last shell that takes its weight.
 * @param k_y The frequency of the row along y.
 * @param begin The frequency along x of the first sample. Not negative.
 * @param count The number of samples.
 * @param weights Receives the weight of each sample.
 */
template <typename T>
void fill_shell_weights(
	const T *radial,
	std::ptrdiff_t radial_stride,
	std::ptrdiff_t last_shell,
	std::ptrdiff_t k_y,
	std::ptrdiff_t begin,
	std::int32_t count,
	T *weights
) noexcept;

} // namespace cpu
} // namespace rexlib

#include "shell_weights.inl"
