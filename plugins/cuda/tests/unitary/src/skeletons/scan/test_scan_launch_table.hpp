// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../reduction/test_reducer_launch_table.hpp"

#include <skeletons/scan/reducer_scan_launchers.hpp>
#include <skeletons/scan/scan_launcher.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Tell whether an entry of a scan launch table holds launchers, and
 * check that it holds both the reduction of the chunks and the scan pass,
 * or neither.
 *
 * @param launcher The entry.
 * @return true If there are launchers.
 */
inline bool has_launcher(const scan_launcher &launcher)
{
	const bool has_scan = launcher.scan != nullptr;
	CHECK( has_launcher(launcher.reduction) == has_scan );
	return has_scan;
}

/**
 * @brief Check that the launchers of a scan that a portable reducer
 * computes are those of the element types the operation takes.
 *
 * @tparam Reducer The reducer.
 * @tparam Op The operation.
 * @param operation The operation, with parameters its signature accepts on
 * an input of @p extents.
 * @param extents The extents of the input.
 * @return std::size_t The number of launchers.
 */
template <typename Reducer, typename Op>
std::size_t check_reducer_scan_launch_table(
	const Op &operation,
	const std::vector<std::size_t> &extents
)
{
	return check_launch_table(
		operation,
		reducer_scan_launchers<Op, Reducer>::get(),
		[] (numerical_type pivot)
		{
			return std::vector<numerical_type>(1, pivot);
		},
		extents
	);
}

} // namespace cuda
} // namespace rexlib
