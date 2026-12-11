// SPDX-License-Identifier: GPL-3.0-only

#include "mean_reducer.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename A, typename T>
REXLIB_PORTABLE_FUNCTION inline
A mean_reducer::lift(T value) const noexcept
{
	return static_cast<A>(value);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A mean_reducer::merge(A accumulator, A other) const noexcept
{
	return sum_of(accumulator, other);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<A>::value, A>::type
mean_reducer::finalize(A accumulator, std::size_t count) const noexcept
{
	// An average of nothing divides zero by zero: a NaN, as NumPy gives.
	return accumulator / static_cast<A>(count);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<A>::value, A>::type
mean_reducer::finalize(A accumulator, std::size_t count) const noexcept
{
	using part_type = typename A::value_type;
	const auto divisor = static_cast<part_type>(count);
	return A(accumulator.real() / divisor, accumulator.imag() / divisor);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<A>::value, A>::type
mean_reducer::identity() const noexcept
{
	return A(0);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<A>::value, A>::type
mean_reducer::identity() const noexcept
{
	using part_type = typename A::value_type;
	return A(part_type(0), part_type(0));
}

} // namespace portable
} // namespace rexlib
