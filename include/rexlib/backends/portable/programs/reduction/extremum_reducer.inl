// SPDX-License-Identifier: GPL-3.0-only

#include "extremum_reducer.hpp"

#include "../../numerical/ordering.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <extremum Which>
template <typename A, typename T>
REXLIB_PORTABLE_FUNCTION inline
A extremum_reducer<Which>::lift(T value) const noexcept
{
	return static_cast<A>(value);
}

template <extremum Which>
template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_floating_point<A>::value, A>::type
extremum_reducer<Which>::merge(A accumulator, A other) const noexcept
{
	return Which == extremum::largest
		? maximum_of(accumulator, other)
		: minimum_of(accumulator, other);
}

template <extremum Which>
template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_floating_point<A>::value, A>::type
extremum_reducer<Which>::merge(A accumulator, A other) const noexcept
{
	using std::isnan;
	using std::signbit;

	constexpr bool largest = Which == extremum::largest;
	// `other` comes first if it is below the accumulator for the smallest,
	// and above it for the largest.
	const A before = largest ? accumulator : other;
	const A after = largest ? other : accumulator;

	// The first NaN wins, then the extremum, and of two zeros the one of
	// the extremum's sign.
	const bool takes_other = isnan(other)
		? !isnan(accumulator)
		: before < after
			|| (other == accumulator && signbit(other) != largest);
	return takes_other ? other : accumulator;
}

template <extremum Which>
template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A extremum_reducer<Which>::finalize(
	A accumulator,
	std::size_t /*count*/
) const noexcept
{
	return accumulator;
}

} // namespace portable
} // namespace rexlib
