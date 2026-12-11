// SPDX-License-Identifier: GPL-3.0-only

#include "amin_reducer.hpp"

#include "../../numerical/ordering.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename A, typename T>
REXLIB_PORTABLE_FUNCTION inline
A amin_reducer::lift(T value) const noexcept
{
	return static_cast<A>(value);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_floating_point<A>::value, A>::type
amin_reducer::merge(A accumulator, A other) const noexcept
{
	return minimum_of(accumulator, other);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_floating_point<A>::value, A>::type
amin_reducer::merge(A accumulator, A other) const noexcept
{
	using std::isnan;
	using std::signbit;

	// The first NaN wins, then the smaller value, and of two zeros the
	// negative one.
	const bool takes_other = isnan(other)
		? !isnan(accumulator)
		: other < accumulator || (other == accumulator && signbit(other));
	return takes_other ? other : accumulator;
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A amin_reducer::finalize(A accumulator, std::size_t /*count*/) const noexcept
{
	return accumulator;
}

} // namespace portable
} // namespace rexlib
