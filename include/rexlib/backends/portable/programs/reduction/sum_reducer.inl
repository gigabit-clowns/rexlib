// SPDX-License-Identifier: GPL-3.0-only

#include "sum_reducer.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename A, typename T>
REXLIB_PORTABLE_FUNCTION inline
A sum_reducer::lift(T value) const noexcept
{
	return static_cast<A>(value);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A sum_reducer::merge(A accumulator, A other) const noexcept
{
	return sum_of(accumulator, other);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A sum_reducer::finalize(A accumulator, std::size_t /*count*/) const noexcept
{
	return accumulator;
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<A>::value, A>::type
sum_reducer::identity() const noexcept
{
	return A(0);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<A>::value, A>::type
sum_reducer::identity() const noexcept
{
	using part_type = typename A::value_type;
	return A(part_type(0), part_type(0));
}

} // namespace portable
} // namespace rexlib
