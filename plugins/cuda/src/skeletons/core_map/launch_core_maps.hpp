// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "core_map_launcher.hpp"
#include "core_map_plan.hpp"

#include "../../loops/device_core.hpp"

#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <memory>

namespace rexlib
{
namespace cuda
{

class device_table;
class kernel_layout;
class launch_context;

/**
 * @brief Issue the launches of a core map over a layout, after the uses of
 * the tables its kernels read.
 *
 * Each launch walks the cores of the plan at one position of the axes the
 * host walks. The uses of the tables are recorded once the launches are
 * issued, and also when one of them throws, since those issued before it
 * read the tables too.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 * @param plan The walk and the schedule of the cores.
 * @param layout The layout the launches walk: the plan's, or one with an
 * operand replaced.
 * @param launcher The kernels.
 * @param tables The device tables the kernels read.
 * @param outputs The outputs, on the device.
 * @param inputs The inputs, on the device.
 * @param output_cores The cores of the outputs.
 * @param input_cores The cores of the inputs.
 * @param context The stream and the device's profile.
 *
 * @throws std::invalid_argument If a table is of another device than the
 * current one.
 */
template <std::size_t Outputs, std::size_t Inputs>
void launch_core_maps(
	const core_map_plan &plan,
	const kernel_layout &layout,
	const bound_core_map_launcher<Outputs, Inputs> &launcher,
	span<const std::shared_ptr<const device_table>> tables,
	const std::array<void*, Outputs> &outputs,
	const std::array<const void*, Inputs> &inputs,
	const std::array<device_core, Outputs> &output_cores,
	const std::array<device_core, Inputs> &input_cores,
	const launch_context &context
);

} // namespace cuda
} // namespace rexlib

#include "launch_core_maps.inl"
