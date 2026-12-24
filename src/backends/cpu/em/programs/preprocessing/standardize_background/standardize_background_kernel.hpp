// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "centred_ball.hpp"
#include "background_moments_kernel.hpp"
#include "standardization_map_kernel.hpp"

#include <rexlib/core/platform/constexpr.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Reduce-map kernel of a background standardization.
 *
 * The first reduction computes the mean and the scale of the finite
 * background elements. The second computes them again over those whose
 * value, standardized with the first, lies within the bounds. The map
 * standardizes with the second, and replaces every element it does not
 * keep with a draw keyed by the key of the image.
 *
 * Its statistics are the mean and the scale, in that order.
 */
class standardize_background_kernel
{
public:
	using statistics_type = std::array<double, 2>;

	static REXLIB_CONST_CONSTEXPR std::size_t pass_count = 2;

	/**
	 * @brief Construct the kernel.
	 *
	 * @param background The ball outside which an image is background.
	 * @param lower_bound The lowest standardized value kept.
	 * @param upper_bound The highest standardized value kept.
	 */
	standardize_background_kernel(
		centred_ball background,
		double lower_bound,
		double upper_bound
	);

	/**
	 * @brief Make the reduction of a pass.
	 *
	 * @param pass The pass, 0 or 1.
	 * @param previous The statistics of the pass before.
	 * @return background_moments_kernel The reduction. It refers to the
	 * ball of this kernel.
	 */
	background_moments_kernel make_reduction(
		std::size_t pass,
		const statistics_type &previous
	) const noexcept;

	/**
	 * @brief Make the map of an image.
	 *
	 * @tparam Value The element type of the value.
	 * @param statistics The statistics of the last pass.
	 * @param inputs The value and the key, placed at the image.
	 * @param counter The counter of the first element of the image.
	 * @return standardization_map_kernel The map.
	 */
	template <typename Value>
	standardization_map_kernel make_map(
		const statistics_type &statistics,
		const std::tuple<const Value*, const std::uint64_t*> &inputs,
		std::size_t counter
	) const noexcept;

private:
	centred_ball m_background;
	double m_lower_bound;
	double m_upper_bound;
	standard_normal_run m_draws;
};

} // namespace cpu
} // namespace rexlib

#include "standardize_background_kernel.inl"
