// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include "box_window.hpp"
#include "kaiser_bessel_window.hpp"
#include "triangle_window.hpp"

#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Call a visitor with the evaluator of a gridding window.
 *
 * The evaluator is a @ref box_window, a @ref triangle_window or a
 * @ref kaiser_bessel_window, as the profile of the window says.
 *
 * @tparam T The type the evaluator computes weights in.
 * @tparam Visitor Functor callable with each of the three evaluators,
 * returning the same type for all of them.
 * @param window The gridding window.
 * @param visitor The visitor.
 * @return What the visitor returns.
 */
template <typename T, typename Visitor>
auto visit_gridding_window(
	const em::gridding_window &window,
	Visitor &&visitor
) -> decltype(std::forward<Visitor>(visitor)(box_window()));

} // namespace cpu
} // namespace rexlib

#include "visit_gridding_window.inl"
