// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Write the sine of a phase at each sample of a run.
 *
 * The phases are computed a block at a time, apart from their sines.
 *
 * @tparam T The real type of the phases, float or double.
 * @tparam Phase Callable invoked as `phase(offset)`, with the position of a
 * sample within the run as a T. It returns the phase of the sample.
 * @tparam Output Random access to the values: a pointer or a
 * strided_pointer_iterator.
 * @param sine Evaluates the sine.
 * @param phase The phase.
 * @param count The number of samples.
 * @param values Receives the sine of each sample.
 */
template <typename T, typename Phase, typename Output>
void evaluate_sine_run(
	unary_run_function<T> sine,
	const Phase &phase,
	std::size_t count,
	Output values
);

} // namespace cpu
} // namespace rexlib

#include "sine_run.inl"
