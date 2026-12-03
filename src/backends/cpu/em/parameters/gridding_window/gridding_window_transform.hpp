// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/em/ops/parameters/gridding_profile.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Fourier transform of the one-dimensional window of a
 * gridding_window, scaled to 1 at the frequency 0.
 *
 * With sinc(x) = sin(pi x) / (pi x), the transform at a frequency of u
 * cycles per voxel is:
 * - sinc(u) for a box;
 * - sinc(u)^2 for a triangle;
 * - sinh(r) / r for a Kaiser-Bessel window of half-width w and shape beta,
 *   with r = sqrt(beta^2 - (2 pi w u)^2), divided by sinh(beta) / beta.
 *   Where r is imaginary, sinh(r) / r is sin(|r|) / |r|.
 */
class gridding_window_transform
{
public:
	/**
	 * @brief Construct the transform of a window.
	 *
	 * @param window The window.
	 */
	explicit gridding_window_transform(
		const em::gridding_window &window
	) noexcept;

	/**
	 * @brief Evaluate the transform at a frequency.
	 *
	 * @param frequency The frequency, in cycles per voxel.
	 * @return double The transform. 1 at the frequency 0.
	 */
	double evaluate(double frequency) const noexcept;

private:
	em::gridding_profile m_profile;
	double m_angular_width;
	double m_squared_shape;
	double m_normalization;
};

} // namespace cpu
} // namespace rexlib
