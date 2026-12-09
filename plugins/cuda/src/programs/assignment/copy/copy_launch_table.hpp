// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../loops/flat_layout.hpp"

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
 * @brief Launch a copy from one element type to another.
 *
 * @param stream The stream the work is issued on.
 * @param geometry The geometry of the launch, sized for the elements of
 * @p layout.
 * @param layout Where the elements are: the destination's from
 * @p destination, then the source's from @p source.
 * @param destination The start of the destination's buffer, reachable from
 * the device.
 * @param source The start of the source's buffer, reachable from the
 * device.
 *
 * @throws error If the launch fails.
 */
using copy_launcher = void (*)(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<2> &layout,
	void *destination,
	const void *source
);

/// Number of element types.
constexpr std::size_t copy_type_count =
	static_cast<std::size_t>(numerical_type::count);

/// The launchers of a copy, by destination type and then source type, in
/// the order of numerical_type. Null where @ref copy_support rejects the
/// pair. A type into itself is moved as words of its size.
using copy_launch_table = std::array<
	std::array<copy_launcher, copy_type_count>,
	copy_type_count
>;

/// The launchers of a copy.
extern const copy_launch_table copy_launchers;

} // namespace cuda
} // namespace rexlib
