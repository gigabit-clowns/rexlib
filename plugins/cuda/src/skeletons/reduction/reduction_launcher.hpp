// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../loops/flat_layout.hpp"
#include "../../loops/reduction_pass.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cstddef>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Launch a pass of a reduction over operands of given element types.
 *
 * @tparam Inputs Number of inputs.
 * @tparam Counters Number of counters of the reduced layout, after the
 * inputs.
 * @param stream The stream the work is issued on.
 * @param grid_size Blocks of the grid, from @ref make_reduction_grid_size.
 * Nothing is launched for none.
 * @param pass The pass.
 * @param kept Where the kept elements are: those of each input from its
 * pointer, then those of the output.
 * @param reduced Where the reduced elements of each input are, from its
 * kept element, and then the index of each element within the reduced
 * space for each counter.
 * @param output The start of the buffer of the output, reachable from the
 * device.
 * @param inputs The start of the buffer of each input, reachable from the
 * device.
 * @param scratch The accumulators the first pass leaves and the second
 * reads, one per kept element and chunk, when the plan has two passes.
 *
 * @throws error If the launch fails.
 */
template <std::size_t Inputs, std::size_t Counters = 0>
using reduction_launch_signature = void (
	cudaStream_t stream,
	unsigned grid_size,
	const reduction_pass &pass,
	const flat_layout<Inputs + 1> &kept,
	const flat_layout<Inputs + Counters> &reduced,
	void *output,
	const std::array<const void*, Inputs> &inputs,
	void *scratch
);

/**
 * @brief The launcher of a reduction over operands of given element types,
 * and the accumulator its passes leave in scratch.
 *
 * Plain, so that a `.cu` makes it and a `.cpp` reads it: the accumulator
 * is a type of the device.
 *
 * @tparam Inputs Number of inputs.
 * @tparam Counters Number of counters of the reduced layout.
 */
template <std::size_t Inputs, std::size_t Counters = 0>
struct reduction_launcher
{
	/// Launches a pass, as @ref reduction_launch_signature describes. Null
	/// where there is no launcher.
	reduction_launch_signature<Inputs, Counters> *launch;

	/// The size in bytes of an accumulator.
	std::size_t accumulator_size;

	/// The alignment in bytes of an accumulator.
	std::size_t accumulator_alignment;
};

/**
 * @brief The launchers of a reduction whose type rule has one pivot: one
 * for each element type of the pivot, in the order of numerical_type, with
 * no launch function where the rule does not admit the type.
 *
 * @tparam Inputs Number of inputs.
 * @tparam Counters Number of counters of the reduced layout.
 */
template <std::size_t Inputs, std::size_t Counters = 0>
using reduction_launch_table = std::array<
	reduction_launcher<Inputs, Counters>,
	static_cast<std::size_t>(numerical_type::count)
>;

} // namespace cuda
} // namespace rexlib
