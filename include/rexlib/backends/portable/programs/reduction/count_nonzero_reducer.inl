// SPDX-License-Identifier: GPL-3.0-only

#include "count_nonzero_reducer.hpp"

#include "../../numerical/arithmetic.hpp"
#include "../../numerical/boolean_cast.hpp"

namespace rexlib
{
namespace portable
{

template <typename A, typename T>
REXLIB_PORTABLE_FUNCTION inline
A count_nonzero_reducer::lift(T value) const noexcept
{
	return boolean_cast(value) ? A(1) : A(0);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A count_nonzero_reducer::merge(A accumulator, A other) const noexcept
{
	return sum_of(accumulator, other);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A count_nonzero_reducer::finalize(
	A accumulator,
	std::size_t /*count*/
) const noexcept
{
	return accumulator;
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A count_nonzero_reducer::identity() const noexcept
{
	return A(0);
}

} // namespace portable
} // namespace rexlib
