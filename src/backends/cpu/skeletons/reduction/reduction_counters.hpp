// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/indices/element_index_tags.hpp>

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Get the counters of a reduction that hands its kernel no index,
 * which are none.
 *
 * @param axes The reduced axes, in any order.
 * @return std::vector<std::vector<std::size_t>> No counter.
 */
std::vector<std::vector<std::size_t>> make_reduction_counters(
	span<const std::size_t> axes,
	no_index_tag
);

/**
 * @brief Get the counter of the linear index over the reduced axes.
 *
 * @param axes The reduced axes, in any order.
 * @return std::vector<std::vector<std::size_t>> One counter, counting every
 * reduced axis.
 */
std::vector<std::vector<std::size_t>> make_reduction_counters(
	span<const std::size_t> axes,
	linear_index_tag
);

/**
 * @brief Get the counters of the coordinates along the reduced axes.
 *
 * @param axes The reduced axes, in any order.
 * @return std::vector<std::vector<std::size_t>> One counter per reduced
 * axis, counting that axis alone, in ascending order of the axes.
 */
std::vector<std::vector<std::size_t>> make_reduction_counters(
	span<const std::size_t> axes,
	multidimensional_index_tag
);

} // namespace cpu
} // namespace rexlib
