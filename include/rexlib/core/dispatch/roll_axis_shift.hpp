// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/dynamic_shared_object.h>

#include <cstddef>

namespace rexlib
{

/**
 * @brief A cyclic shift along one axis.
 *
 * The shift is how far every element moves forward along the axis,
 * wrapping around its end: along that axis alone,
 * `output[(i + shift) % extent] == input[i]`. So `output[shift] == input[0]`
 * and `output[0] == input[extent - shift]` for a shift in `(0, extent)`.
 * Any distance is allowed: a whole number of extents leaves the axis as it
 * is.
 */
class roll_axis_shift
{
public:
	/**
	 * @brief Construct a shift.
	 *
	 * @param axis The axis.
	 * @param shift How far every element moves forward along it.
	 */
	REXLIB_API
	roll_axis_shift(std::size_t axis, std::size_t shift) noexcept;

	/**
	 * @brief Get the axis.
	 *
	 * @return std::size_t The axis.
	 */
	REXLIB_API
	std::size_t get_axis() const noexcept;

	/**
	 * @brief Get how far every element moves forward along the axis.
	 *
	 * @return std::size_t The distance, in elements.
	 */
	REXLIB_API
	std::size_t get_shift() const noexcept;

private:
	std::size_t m_axis;
	std::size_t m_shift;
};

} // namespace rexlib
