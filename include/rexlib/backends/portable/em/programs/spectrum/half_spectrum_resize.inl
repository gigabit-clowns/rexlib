// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_resize.hpp"
#include "signed_frequency.hpp"

namespace rexlib
{
namespace portable
{

template <typename Integer>
REXLIB_PORTABLE_FUNCTION inline
Integer get_resized_source_row(
	Integer row,
	Integer resized_extent,
	Integer spectrum_extent
) noexcept
{
	const auto frequency = signed_frequency(row, resized_extent);
	if (frequency < 0)
	{
		return -frequency <= spectrum_extent / 2
			? frequency + spectrum_extent
			: Integer(-1);
	}
	return frequency <= (spectrum_extent - 1) / 2 ? frequency : Integer(-1);
}

template <typename Integer>
REXLIB_PORTABLE_FUNCTION inline
Integer get_resized_column_count(
	Integer resized_extent,
	Integer spectrum_extent
) noexcept
{
	const auto resized = resized_extent / 2;
	const auto spectrum = spectrum_extent / 2;
	return (resized < spectrum ? resized : spectrum) + 1;
}

} // namespace portable
} // namespace rexlib
