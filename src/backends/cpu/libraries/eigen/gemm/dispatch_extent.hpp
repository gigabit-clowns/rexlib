// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Dispatch a run time extent to a compile time constant.
 *
 * The extents one to four are handed to the visitor as a
 * std::integral_constant<int, extent>. Any other extent is handed over as
 * it arrived, a std::size_t, and the visitor decides what a dimension
 * without a literal means.
 *
 * @tparam F The visitor. It is invocable with a
 * std::integral_constant<int, N> for N from one to four, and with a
 * std::size_t, and returns the same type from all of them.
 * @param extent The extent.
 * @param f The visitor.
 * @return What the visitor returns.
 */
template <typename F>
auto dispatch_extent(std::size_t extent, F &&f);

} // namespace cpu
} // namespace rexlib

#include "dispatch_extent.inl"
