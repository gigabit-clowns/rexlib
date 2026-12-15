// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/program_cache_key.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The key of the table of a Kaiser-Bessel window on a device, in an
 * element type.
 */
class kaiser_bessel_table_key final
	: public program_cache_key
{
public:
	/**
	 * @brief Construct the key of a window.
	 *
	 * @param ordinal The device.
	 * @param half_width The half-width of the window.
	 * @param shape The shape of the window.
	 * @param type The element type of the table.
	 */
	kaiser_bessel_table_key(
		int ordinal,
		double half_width,
		double shape,
		numerical_type type
	) noexcept;

	std::size_t hash() const noexcept override;
	bool equals(const program_cache_key &other) const noexcept override;

private:
	int m_ordinal;
	double m_half_width;
	double m_shape;
	numerical_type m_type;
};

/**
 * @brief The key of the phases of the prepared volumes of an odd extent on
 * a device.
 */
class slice_volume_phases_key final
	: public program_cache_key
{
public:
	/**
	 * @brief Construct the key of an extent.
	 *
	 * @param ordinal The device.
	 * @param extent The extent N of the volumes.
	 */
	slice_volume_phases_key(int ordinal, std::size_t extent) noexcept;

	std::size_t hash() const noexcept override;
	bool equals(const program_cache_key &other) const noexcept override;

private:
	int m_ordinal;
	std::size_t m_extent;
};

} // namespace cuda
} // namespace rexlib
