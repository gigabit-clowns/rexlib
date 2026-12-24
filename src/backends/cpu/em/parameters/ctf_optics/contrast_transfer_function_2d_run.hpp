// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_2d.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Evaluate a contrast transfer function at a run of consecutive
 * frequencies along x.
 *
 * @tparam T The real type the function is evaluated in, float or double.
 * @tparam Output Random access to the values: a pointer or a
 * strided_pointer_iterator.
 * @param sine Evaluates the sine.
 * @param function The function.
 * @param k_x The first frequency along x, in samples.
 * @param k_y The frequency along y, in samples.
 * @param count The number of frequencies.
 * @param values Receives c(k_x + i, k_y) for each i below @p count.
 *
 * @see evaluate_sine_run
 */
template <typename T, typename Output>
void evaluate_run_along_x(
	unary_run_function<T> sine,
	const portable::contrast_transfer_function_2d<T> &function,
	T k_x,
	T k_y,
	std::size_t count,
	Output values
) noexcept;

/**
 * @brief Evaluate a contrast transfer function at a run of consecutive
 * frequencies along y.
 *
 * @tparam T The real type the function is evaluated in, float or double.
 * @tparam Output Random access to the values: a pointer or a
 * strided_pointer_iterator.
 * @param sine Evaluates the sine.
 * @param function The function.
 * @param k_x The frequency along x, in samples.
 * @param k_y The first frequency along y, in samples.
 * @param count The number of frequencies.
 * @param values Receives c(k_x, k_y + i) for each i below @p count.
 *
 * @see evaluate_sine_run
 */
template <typename T, typename Output>
void evaluate_run_along_y(
	unary_run_function<T> sine,
	const portable::contrast_transfer_function_2d<T> &function,
	T k_x,
	T k_y,
	std::size_t count,
	Output values
) noexcept;

} // namespace cpu
} // namespace rexlib

#include "contrast_transfer_function_2d_run.inl"
