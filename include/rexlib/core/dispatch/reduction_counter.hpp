// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{

/**
 * @brief Get the axes of the counter of the linear index of an element
 * within the reduced space of a reduction.
 *
 * Handed to a @ref reduction_layout_plan as one of its counters, they give
 * the position of each element along the reduced axes in row-major order.
 *
 * @param axes The reduced axes, in any order, possibly repeated.
 * @return std::vector<std::size_t> The reduced axes, ascending and each
 * once.
 */
REXLIB_API
std::vector<std::size_t> make_reduction_counter(span<const std::size_t> axes);

} // namespace rexlib
