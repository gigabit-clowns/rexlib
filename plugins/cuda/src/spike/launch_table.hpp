// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// A0 spike, E5. What a host builder and a device translation unit share: a
// launcher type and one non-template table per operation, indexed by
// element type, null where the operation does not support the type.

#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cstddef>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{
namespace spike
{

using binary_launcher = void (*)(
	cudaStream_t stream,
	std::size_t count,
	void *result,
	const void *x,
	const void *y
);

using binary_launch_table = std::array<
	binary_launcher,
	static_cast<std::size_t>(numerical_type::count)
>;

extern const binary_launch_table add_launch_table;
extern const binary_launch_table floor_divide_launch_table;

/**
 * @brief Launch the entry of a table for an element type.
 *
 * @return false The table has no entry for the type.
 */
bool launch_binary(
	const binary_launch_table &table,
	numerical_type type,
	cudaStream_t stream,
	std::size_t count,
	void *result,
	const void *x,
	const void *y
);

} // namespace spike
} // namespace cuda
} // namespace rexlib
