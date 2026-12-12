// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../loops/flat_layout.hpp"
#include "../../loops/top_selection_pass.hpp"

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
 * @brief Launch a pass of a selection by threads or by blocks over a source
 * of given element type.
 *
 * @param stream The stream the work is issued on.
 * @param grid_size Blocks of the grid, from
 * @ref make_top_selection_grid_size. Nothing is launched for none.
 * @param pass The pass.
 * @param lines Where the first element of each line is: of the values, the
 * indices and the source.
 * @param axis_strides The strides of the values, the indices and the
 * source along the axis, in bytes.
 * @param memory The memory of the selection.
 *
 * @throws error If the launch fails.
 */
using top_selection_launch_signature = void (
	cudaStream_t stream,
	unsigned grid_size,
	const top_selection_pass &pass,
	const flat_layout<3> &lines,
	const std::array<std::int64_t, 3> &axis_strides,
	const top_selection_memory &memory
);

/**
 * @brief Launch the selection by sorting of a group of lines over a source
 * of given element type: stage the entries, sort them and write the first
 * of each line.
 *
 * @param stream The stream the work is issued on.
 * @param pass The group of lines.
 * @param lines Where the first element of each line of the launch is: of
 * the values, the indices and the source.
 * @param axis_strides The strides of the values, the indices and the
 * source along the axis, in bytes.
 * @param memory The memory of the selection.
 *
 * @throws error If a launch fails.
 */
using top_selection_sort_signature = void (
	cudaStream_t stream,
	const top_selection_sort_pass &pass,
	const flat_layout<3> &lines,
	const std::array<std::int64_t, 3> &axis_strides,
	const top_selection_memory &memory
);

/**
 * @brief Size the temporary storage of the sort of a selection by sorting.
 *
 * Launches nothing.
 *
 * @param entry_count The entries sorted together.
 * @return std::size_t The bytes of temporary storage the sort takes.
 *
 * @throws error If the sort cannot be sized.
 */
using top_selection_sort_storage_signature =
	std::size_t (std::uint64_t entry_count);

/**
 * @brief The launchers of a selection over a source of given element type.
 *
 * Plain, so that a `.cu` makes it and a `.cpp` reads it.
 */
struct top_selection_launcher
{
	/// Launches a pass by threads or by blocks. Null where there is no
	/// launcher.
	top_selection_launch_signature *select;

	/// Launches the selection by sorting of a group of lines. Null where
	/// there is no launcher.
	top_selection_sort_signature *sort;

	/// Sizes the temporary storage of the sort. Null where there is no
	/// launcher.
	top_selection_sort_storage_signature *size_sort_storage;

};

/**
 * @brief The launchers of a selection whose type rule has one pivot: one
 * for each element type of the pivot, in the order of numerical_type, with
 * no launch functions where the rule does not admit the type.
 */
using top_selection_launch_table = std::array<
	top_selection_launcher,
	static_cast<std::size_t>(numerical_type::count)
>;

} // namespace cuda
} // namespace rexlib
