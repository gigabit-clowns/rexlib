// SPDX-License-Identifier: GPL-3.0-only

#include "amax_reducer.hpp"

#include "../../numerical/ordering.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename A, typename T>
REXLIB_PORTABLE_FUNCTION inline
A amax_reducer::lift(T value) const noexcept
{
	return static_cast<A>(value);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_floating_point<A>::value, A>::type
amax_reducer::merge(A accumulator, A other) const noexcept
{
	return maximum_of(accumulator, other);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_floating_point<A>::value, A>::type
amax_reducer::merge(A accumulator, A other) const noexcept
{
	using std::isnan;
	using std::signbit;

	// The first NaN wins, then the larger value, and of two zeros the
	// positive one.
	const bool takes_other = isnan(other)
		? !isnan(accumulator)
		: accumulator < other || (other == accumulator && !signbit(other));
	return takes_other ? other : accumulator;
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A amax_reducer::finalize(A accumulator, std::size_t /*count*/) const noexcept
{
	return accumulator;
}

} // namespace portable
} // namespace rexlib
