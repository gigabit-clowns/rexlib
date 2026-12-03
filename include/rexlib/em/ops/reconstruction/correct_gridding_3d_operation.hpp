// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/em/em_component.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/reconstruction/gridding_correction_rules.hpp>

#include <cstddef>

namespace rexlib
{
namespace em
{

REXLIB_DECLARE_OPERATION_TRAITS(
	correct_gridding_3d,
	em_component,
	REXLIB_OPERANDS("corrected"),
	REXLIB_OPERANDS("volume"),
	gridding_correction_3d_shape_rule,
	gridding_correction_type_rule
);

/**
 * @brief Divide volumes by the Fourier transform of a gridding window.
 *
 * `volume` has the core axes (n_z, n_y, n_x), and `corrected` the shape of
 * `volume`. The origin of each axis of extent m lies at the index m / 2,
 * rounded down. The element at the index (i, j, k) is divided by
 * F(u(i, n_z)) F(u(j, n_y)) F(u(k, n_x)), where
 * u(i, m) = (i - m / 2) / M is a frequency in cycles per voxel of a grid
 * of extent M, the grid extent of the operation.
 *
 * F is the Fourier transform of the one-dimensional window of the profile
 * of the gridding window, scaled to 1 at the frequency 0. With
 * sinc(u) = sin(pi u) / (pi u):
 * - F(u) = sinc(u) for a box;
 * - F(u) = sinc(u)^2 for a triangle;
 * - F(u) = sinh(r) / r divided by sinh(beta) / beta for a Kaiser-Bessel
 *   window of half-width w and shape beta, with
 *   r = sqrt(beta^2 - (2 pi w u)^2). Where r is imaginary, sinh(r) / r is
 *   sin(|r|) / |r|.
 *
 * Where F is 0, the result is infinite or not a number.
 *
 * @see gridding_window
 * @see insert_slices_operation
 */
REXLIB_BEGIN_TEMPLATE_BASE
class REXLIB_API correct_gridding_3d_operation final
	: public trivial_operation<
		correct_gridding_3d_operation,
		correct_gridding_3d_operation_traits
	>
{
public:
	/**
	 * @brief Construct the correction for a gridding window.
	 *
	 * @param window The gridding window.
	 * @param grid_extent The extent M of the grid the frequencies are
	 * measured on, in voxels.
	 *
	 * @throws std::invalid_argument When @p grid_extent is zero.
	 */
	correct_gridding_3d_operation(
		const gridding_window &window,
		std::size_t grid_extent
	);

	/**
	 * @brief Get the gridding window.
	 *
	 * @return const gridding_window& The window.
	 */
	const gridding_window& get_window() const noexcept;

	/**
	 * @brief Get the extent of the grid the frequencies are measured on.
	 *
	 * @return std::size_t The extent M, in voxels.
	 */
	std::size_t get_grid_extent() const noexcept;

private:
	gridding_window m_window;
	std::size_t m_grid_extent;
};
REXLIB_END_TEMPLATE_BASE

} // namespace em
} // namespace rexlib
