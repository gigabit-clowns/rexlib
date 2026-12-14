// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../loops/core_map_schedule.hpp"
#include "../../loops/core_walk.hpp"
#include "../../loops/device_core.hpp"
#include "../../loops/flat_layout.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cstddef>
#include <functional>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

struct launch_geometry;

/**
 * @brief Launch the kernel of a core map program over operands of given
 * element types.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 * @param stream The stream the work is issued on.
 * @param geometry The geometry of the launch, from
 * @ref make_core_map_geometry.
 * @param layout Where each batch element is: the first element of the core
 * of each output from its pointer, then that of each input from its own.
 * @param walk The walk of the core of the outputs.
 * @param schedule How the threads share out the positions.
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
using core_map_launch_signature = void (
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<Outputs + Inputs> &layout,
	const core_walk &walk,
	const core_map_schedule &schedule,
	const std::array<void*, Outputs> &outputs,
	const std::array<const void*, Inputs> &inputs,
	const std::array<device_core, Outputs> &output_cores,
	const std::array<device_core, Inputs> &input_cores
);

/**
 * @brief What a core map program launches its kernel with: a launcher that
 * carries what its kernel takes of the operation. Called as
 * @ref core_map_launch_signature describes.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 */
template <std::size_t Outputs, std::size_t Inputs>
using bound_core_map_launcher =
	std::function<core_map_launch_signature<Outputs, Inputs>>;

/**
 * @brief Make the launcher of a core map program from what its kernel
 * takes of the operation, derived on the host when the program is built.
 *
 * @tparam Arguments The arguments, a `std::tuple`.
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 * @param arguments The arguments.
 * @return bound_core_map_launcher The launcher, which holds them.
 */
template <typename Arguments, std::size_t Outputs, std::size_t Inputs>
using core_map_launcher_binder =
	bound_core_map_launcher<Outputs, Inputs> (*)(const Arguments &arguments);

/**
 * @brief The binders of a core map program whose type rule has one pivot:
 * one for each element type of the pivot, in the order of numerical_type,
 * null where the rule does not admit the type.
 *
 * @tparam Arguments The arguments the binders take, a `std::tuple`.
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 */
template <typename Arguments, std::size_t Outputs, std::size_t Inputs>
using core_map_binder_table = std::array<
	core_map_launcher_binder<Arguments, Outputs, Inputs>,
	static_cast<std::size_t>(numerical_type::count)
>;

} // namespace cuda
} // namespace rexlib
