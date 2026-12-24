// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_1d.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Evaluate a contrast transfer function at a run of consecutive
 * frequencies.
 *
 * @tparam T The real type the function is evaluated in, float or double.
 * @tparam Output Random access to the values: a pointer or a
 * strided_pointer_iterator.
 * @param sine Evaluates the sine.
 * @param function The function.
 * @param first The first frequency, in samples.
 * @param count The number of frequencies.
 * @param values Receives c(first + i) for each i below @p count.
 *
 * @see evaluate_sine_run
 */
template <typename T, typename Output>
void evaluate_run(
	unary_run_function<T> sine,
	const portable::contrast_transfer_function_1d<T> &function,
	T first,
	std::size_t count,
	Output values
) noexcept;

} // namespace cpu
} // namespace rexlib

#include "contrast_transfer_function_1d_run.inl"
