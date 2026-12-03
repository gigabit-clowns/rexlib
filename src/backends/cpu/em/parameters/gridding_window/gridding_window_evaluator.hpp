// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include "box_window.hpp"
#include "kaiser_bessel_window.hpp"
#include "triangle_window.hpp"

#include <boost/variant2/variant.hpp>

#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The evaluator of a gridding window, held by value.
 *
 * It holds a @ref box_window, a @ref triangle_window or a
 * @ref kaiser_bessel_window, as the profile of the window says. The
 * evaluator is made once, at construction, and visited as many times as
 * needed.
 *
 * @tparam T The type the evaluator computes weights in.
 */
template <typename T>
class gridding_window_evaluator
{
public:
	/**
	 * @brief Construct the evaluator of a gridding window.
	 *
	 * @param window The gridding window.
	 */
	explicit gridding_window_evaluator(const em::gridding_window &window);

	/**
	 * @brief Call a visitor with the evaluator.
	 *
	 * @tparam Visitor Functor callable with each of the three evaluators,
	 * returning the same type for all of them.
	 * @param visitor The visitor.
	 * @return What the visitor returns.
	 */
	template <typename Visitor>
	auto visit(Visitor &&visitor) const
		-> decltype(std::forward<Visitor>(visitor)(box_window()));

private:
	using evaluator_type = boost::variant2::variant<
		box_window,
		triangle_window,
		kaiser_bessel_window<T>
	>;

	static evaluator_type make_evaluator(const em::gridding_window &window);

	evaluator_type m_evaluator;
};

} // namespace cpu
} // namespace rexlib

#include "gridding_window_evaluator.inl"
