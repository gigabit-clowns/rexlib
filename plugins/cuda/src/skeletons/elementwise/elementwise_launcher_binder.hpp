// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "elementwise_launcher.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cstddef>
#include <functional>

namespace rexlib
{
namespace cuda
{

/**
 * @brief What an elementwise program launches its kernel with: a launcher,
 * or one that carries what its kernel takes besides the operands. Called as
 * @ref elementwise_launch_signature describes.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 * @tparam Indices Number of indices the kernel is handed with every
 * element.
 */
template <std::size_t Outputs, std::size_t Inputs, std::size_t Indices = 0>
using bound_elementwise_launcher =
	std::function<elementwise_launch_signature<Outputs, Inputs, Indices>>;

/**
 * @brief Make the launcher of the kernel of an elementwise program whose
 * kernel takes arguments of the operation, over operands of given element
 * types.
 *
 * What the kernel takes is made once, here, for every launch that follows.
 *
 * @tparam Arguments The arguments, a `std::tuple`.
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 * @tparam Indices Number of indices the kernel is handed with every
 * element.
 * @param arguments The arguments.
 * @return bound_elementwise_launcher The launcher, which holds what its
 * kernel takes of @p arguments.
 *
 * @throws std::bad_cast If an argument does not convert to the element
 * types.
 */
template <
	typename Arguments,
	std::size_t Outputs,
	std::size_t Inputs,
	std::size_t Indices = 0
>
using elementwise_launcher_binder =
	bound_elementwise_launcher<Outputs, Inputs, Indices> (*)(
		const Arguments &arguments
	);

/**
 * @brief The binders of an elementwise program whose type rule has one
 * pivot: one for each element type of the pivot, in the order of
 * numerical_type, null where the rule does not admit the type.
 *
 * @tparam Arguments The arguments the binders take, a `std::tuple`.
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 * @tparam Indices Number of indices the kernels are handed with every
 * element.
 */
template <
	typename Arguments,
	std::size_t Outputs,
	std::size_t Inputs,
	std::size_t Indices = 0
>
using elementwise_binder_table = std::array<
	elementwise_launcher_binder<Arguments, Outputs, Inputs, Indices>,
	static_cast<std::size_t>(numerical_type::count)
>;

} // namespace cuda
} // namespace rexlib
