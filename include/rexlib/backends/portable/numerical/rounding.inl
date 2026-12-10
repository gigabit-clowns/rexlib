// SPDX-License-Identifier: GPL-3.0-only

#include "rounding.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T round_half_to_even(T value) noexcept
{
	using std::floor;
	using std::fmod;

	const auto lowered = floor(value);
	const auto fraction = value - lowered;

	if (fraction > T(0.5))
	{
		return lowered + T(1);
	}

	if (fraction < T(0.5))
	{
		// Also the path of a value too large to hold a fractional part.
		return lowered;
	}

	// Exactly halfway, or not finite: the fraction of a value that is not
	// finite is not a number, which compares false against both bounds,
	// and adding one leaves such a value as it was.
	return (fmod(lowered, T(2)) == T(0)) ? lowered : lowered + T(1);
}

} // namespace portable
} // namespace rexlib
