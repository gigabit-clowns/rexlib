// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../elementwise/elementwise_launcher.hpp"
#include "../reduction/reduction_launcher.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cstddef>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The launchers of a reduce-map over operands of given element
 * types, and the statistics the one leaves for the other.
 *
 * Plain, so that a `.cu` makes it and a `.cpp` reads it: the statistics are
 * a type of the device.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 */
template <std::size_t Outputs, std::size_t Inputs>
struct reduce_map_launcher
{
	/// Reduces the inputs into the statistics of every block, its output.
	/// No launch function where there is no launcher.
	reduction_launcher<Inputs> reduction;

	/// Maps every element of the inputs, and the statistics of its block
	/// after them, into the outputs.
	elementwise_launcher<Outputs, Inputs + 1> map;

	/// The size in bytes of the statistics of a block.
	std::size_t statistics_size;

	/// The alignment in bytes of the statistics of a block.
	std::size_t statistics_alignment;
};

/**
 * @brief The launchers of a reduce-map whose type rule has one pivot: one
 * for each element type of the pivot, in the order of numerical_type, with
 * no launch functions where the rule does not admit the type.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 */
template <std::size_t Outputs, std::size_t Inputs>
using reduce_map_launch_table = std::array<
	reduce_map_launcher<Outputs, Inputs>,
	static_cast<std::size_t>(numerical_type::count)
>;

} // namespace cuda
} // namespace rexlib
