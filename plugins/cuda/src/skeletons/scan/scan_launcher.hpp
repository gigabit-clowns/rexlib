// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../reduction/reduction_launcher.hpp"

#include "../../loops/flat_layout.hpp"
#include "../../loops/scan_pass.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Launch a scan pass over operands of given element types.
 *
 * @param stream The stream the work is issued on.
 * @param grid_size Blocks of the grid, from @ref make_scan_grid_size.
 * Nothing is launched for none.
 * @param pass The pass.
 * @param lines Where the first element of each line is: of the output, then
 * of the input.
 * @param axis_strides The strides of the output and of the input along the
 * scan axis, in bytes.
 * @param output The start of the buffer of the output, reachable from the
 * device.
 * @param input The start of the buffer of the input, reachable from the
 * device.
 * @param scratch The accumulators of every line and chunk, which a pass
 * over scratch scans in place and a seeded pass starts its chunks from.
 *
 * @throws error If the launch fails.
 */
using scan_launch_signature = void (
	cudaStream_t stream,
	unsigned grid_size,
	const scan_pass &pass,
	const flat_layout<2> &lines,
	const std::array<std::int64_t, 2> &axis_strides,
	void *output,
	const void *input,
	void *scratch
);

/**
 * @brief The launchers of a scan over operands of given element types.
 *
 * Plain, so that a `.cu` makes it and a `.cpp` reads it.
 */
struct scan_launcher
{
	/// Reduces the chunks of the lines into scratch, with the size and the
	/// alignment of the accumulator. No launch function where there is no
	/// launcher.
	reduction_launcher<1> reduction;

	/// Launches a scan pass, as @ref scan_launch_signature describes. Null
	/// where there is no launcher.
	scan_launch_signature *scan;
};

/**
 * @brief The launchers of a scan whose type rule has one pivot: one for
 * each element type of the pivot, in the order of numerical_type, with no
 * launch functions where the rule does not admit the type.
 */
using scan_launch_table = std::array<
	scan_launcher,
	static_cast<std::size_t>(numerical_type::count)
>;

} // namespace cuda
} // namespace rexlib
