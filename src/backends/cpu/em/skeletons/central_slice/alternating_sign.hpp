// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The phase a voxel of a volume of even extent carries: a sign.
 *
 * exp(-2 pi i g . C / N) with C = N / 2 is (-1) to the sum of the
 * coordinates of g, whichever way round the coordinates are stored. It is
 * the product of a factor of x and a factor of the row (y, z).
 *
 * @tparam T The real type of the factors.
 */
template <typename T>
class alternating_sign
{
public:
	/**
	 * @brief The type of a factor of the phase.
	 */
	using factor_type = T;

	/**
	 * @brief Get the factor of the phase along x.
	 *
	 * @param x The frequency along x.
	 * @return T -1 for an odd x, 1 otherwise.
	 */
	T get_x_factor(std::ptrdiff_t x) const noexcept;

	/**
	 * @brief Get the factor of the phase of a row.
	 *
	 * @param stored_y The stored index along y.
	 * @param stored_z The stored index along z.
	 * @return T -1 for an odd sum of the indices, 1 otherwise.
	 */
	T get_row_factor(
		std::ptrdiff_t stored_y,
		std::ptrdiff_t stored_z
	) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "alternating_sign.inl"
