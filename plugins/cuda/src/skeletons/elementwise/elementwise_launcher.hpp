// SPDX-License-Identifier: GPL-3.0-only

#pragma once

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
 * @brief Launch the kernel of an elementwise program over operands of given
 * element types.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 * @tparam Indices Number of indices the kernel is handed with every
 * element.
 * @param stream The stream the work is issued on.
 * @param geometry The geometry of the launch, sized for the elements of
 * @p layout.
 * @param layout Where the elements are: those of each output from its
 * pointer, then those of each input from its own. Then come the indices, as
 * operands whose offset is the index.
 * @param outputs The start of the buffer of each output, reachable from the
 * device.
 * @param inputs The start of the buffer of each input, reachable from the
 * device.
 *
 * @throws error If the launch fails.
 */
template <std::size_t Outputs, std::size_t Inputs, std::size_t Indices = 0>
using elementwise_launch_signature = void (
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<Outputs + Inputs + Indices> &layout,
	const std::array<void*, Outputs> &outputs,
	const std::array<const void*, Inputs> &inputs
);

/**
 * @brief A function that launches the kernel of an elementwise program
 * over operands of given element types, as
 * @ref elementwise_launch_signature describes.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 * @tparam Indices Number of indices the kernel is handed with every
 * element.
 */
template <std::size_t Outputs, std::size_t Inputs, std::size_t Indices = 0>
using elementwise_launcher =
	elementwise_launch_signature<Outputs, Inputs, Indices>*;

/**
 * @brief The launchers of an elementwise program whose type rule has one
 * pivot: one for each element type of the pivot, in the order of
 * numerical_type, null where the rule does not admit the type. With a rule of
 * alternatives, those of each follow those of the one before it.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 * @tparam Indices Number of indices the kernels are handed with every
 * element.
 * @tparam Alternatives Number of alternatives of the type rule.
 */
template <
	std::size_t Outputs,
	std::size_t Inputs,
	std::size_t Indices = 0,
	std::size_t Alternatives = 1
>
using elementwise_launch_table = std::array<
	elementwise_launcher<Outputs, Inputs, Indices>,
	Alternatives * static_cast<std::size_t>(numerical_type::count)
>;

} // namespace cuda
} // namespace rexlib
