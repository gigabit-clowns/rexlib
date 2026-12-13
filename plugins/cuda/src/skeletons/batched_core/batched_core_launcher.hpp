// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../loops/device_core.hpp"
#include "../../loops/flat_layout.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cstddef>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

struct launch_geometry;

/**
 * @brief Launch the kernel of a batched-core program over operands of given
 * element types.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 * @param stream The stream the work is issued on.
 * @param geometry The geometry of the launch, sized for the batch elements
 * of @p layout.
 * @param layout Where each batch element is: the first element of the core
 * of each output from its pointer, then that of each input from its own.
 * @param outputs The start of the buffer of each output, reachable from the
 * device.
 * @param inputs The start of the buffer of each input, reachable from the
 * device.
 * @param output_cores The core of each output.
 * @param input_cores The core of each input.
 *
 * @throws error If the launch fails.
 */
template <std::size_t Outputs, std::size_t Inputs>
using batched_core_launch_signature = void (
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<Outputs + Inputs> &layout,
	const std::array<void*, Outputs> &outputs,
	const std::array<const void*, Inputs> &inputs,
	const std::array<device_core, Outputs> &output_cores,
	const std::array<device_core, Inputs> &input_cores
);

/**
 * @brief A function that launches the kernel of a batched-core program, as
 * @ref batched_core_launch_signature describes.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 */
template <std::size_t Outputs, std::size_t Inputs>
using batched_core_launcher =
	batched_core_launch_signature<Outputs, Inputs>*;

/**
 * @brief The launchers of a batched-core program whose type rule has one
 * pivot: one for each element type of the pivot, in the order of
 * numerical_type, null where the rule does not admit the type.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 */
template <std::size_t Outputs, std::size_t Inputs>
using batched_core_launch_table = std::array<
	batched_core_launcher<Outputs, Inputs>,
	static_cast<std::size_t>(numerical_type::count)
>;

} // namespace cuda
} // namespace rexlib
