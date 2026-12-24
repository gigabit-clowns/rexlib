// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief Get the row of a spectrum that a row of its resized spectrum
 * takes.
 *
 * The spectrum has n rows and the resized spectrum m, both in the order of
 * signed_frequency. A row of the resized spectrum holds the row of the
 * spectrum at the same frequency when the spectrum has it, a frequency in
 * [-n / 2, (n - 1) / 2], and zeros otherwise. The planes of the spectrum
 * of a volume follow the same rule.
 *
 * @tparam Integer A signed integer type that holds both extents.
 * @param row The row of the resized spectrum, in [0, m).
 * @param resized_extent The extent m of the resized images.
 * @param spectrum_extent The extent n of the images.
 * @return Integer The row of the spectrum, in [0, n), or -1 where the
 * spectrum does not hold the frequency of @p row.
 *
 * @see em::resize_half_spectrum_2d_operation
 * @see em::resize_half_spectrum_3d_operation
 */
template <typename Integer>
REXLIB_PORTABLE_FUNCTION
Integer get_resized_source_row(
	Integer row,
	Integer resized_extent,
	Integer spectrum_extent
) noexcept;

/**
 * @brief Get the number of columns a held row of a resized spectrum takes
 * from the spectrum.
 *
 * Column j holds the frequency j along x in both, so the first
 * min(m / 2, n / 2) + 1 columns are copied, and the rest are zeros.
 *
 * @tparam Integer An integer type that holds both extents.
 * @param resized_extent The extent m of the resized images.
 * @param spectrum_extent The extent n of the images.
 * @return Integer min(m / 2, n / 2) + 1.
 */
template <typename Integer>
REXLIB_PORTABLE_FUNCTION
Integer get_resized_column_count(
	Integer resized_extent,
	Integer spectrum_extent
) noexcept;

} // namespace portable
} // namespace rexlib

#include "half_spectrum_resize.inl"
