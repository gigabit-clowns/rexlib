// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/program_cache_key.hpp>
#include <rexlib/em/ops/parameters/gridding_profile.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <cstddef>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The key of the device table of the gridding correction factors of
 * one axis in a program cache.
 *
 * A cache serves every device of a dispatcher, so the key names the device.
 * The factors are those of em::make_gridding_correction_factors, which
 * depend on the window, the grid extent and the extent of the axis alone,
 * so the axes of a cube share a table.
 */
class gridding_correction_factors_key final
	: public program_cache_key
{
public:
	/**
	 * @brief Name the factors of an axis.
	 *
	 * @param ordinal The device of the table.
	 * @param window The gridding window.
	 * @param grid_extent The extent of the grid the frequencies are measured
	 * on.
	 * @param extent The extent of the axis.
	 */
	gridding_correction_factors_key(
		int ordinal,
		const em::gridding_window &window,
		std::size_t grid_extent,
		std::size_t extent
	) noexcept;

	std::size_t hash() const noexcept override;
	bool equals(const program_cache_key &other) const noexcept override;

private:
	int m_ordinal;
	em::gridding_profile m_profile;
	double m_half_width;
	double m_shape;
	std::size_t m_grid_extent;
	std::size_t m_extent;
};

} // namespace cuda
} // namespace rexlib
