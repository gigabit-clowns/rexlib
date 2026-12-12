// SPDX-License-Identifier: GPL-3.0-only

#include "extremum_location_reducer.hpp"

#include "../../numerical/ordering.hpp"

namespace rexlib
{
namespace portable
{

template <extremum Which>
template <typename A, typename T>
REXLIB_PORTABLE_FUNCTION inline
A extremum_location_reducer<Which>::lift(
	T value,
	std::int64_t index
) const noexcept
{
	using V = typename A::value_type;
	return A{ static_cast<V>(value), index };
}

template <extremum Which>
template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A extremum_location_reducer<Which>::merge(
	A accumulator,
	A other
) const noexcept
{
	// The comparisons of the values decide most merges, so they come
	// first, and the indices are compared only for a tie.
	const bool takes_other =
		!displaces(accumulator.value, other.value) &&
		(displaces(other.value, accumulator.value) ||
			other.index < accumulator.index);
	return takes_other ? other : accumulator;
}

template <extremum Which>
template <typename A>
REXLIB_PORTABLE_FUNCTION inline
std::int64_t extremum_location_reducer<Which>::finalize(
	A accumulator,
	std::size_t /*count*/
) const noexcept
{
	return accumulator.index;
}

template <extremum Which>
template <typename T>
REXLIB_PORTABLE_FUNCTION inline
bool extremum_location_reducer<Which>::displaces(
	T candidate,
	T held
) noexcept
{
	return Which == extremum::largest
		? exceeds(candidate, held)
		: precedes(candidate, held);
}

} // namespace portable
} // namespace rexlib
