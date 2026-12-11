// SPDX-License-Identifier: GPL-3.0-only

#include "arithmetic_reducer.hpp"

namespace rexlib
{
namespace portable
{

template <typename Arithmetic>
template <typename A, typename T>
REXLIB_PORTABLE_FUNCTION inline
A arithmetic_reducer<Arithmetic>::lift(T value) const noexcept
{
	return static_cast<A>(value);
}

template <typename Arithmetic>
template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A arithmetic_reducer<Arithmetic>::merge(A accumulator, A other) const noexcept
{
	return Arithmetic::combine(accumulator, other);
}

template <typename Arithmetic>
template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A arithmetic_reducer<Arithmetic>::finalize(
	A accumulator,
	std::size_t /*count*/
) const noexcept
{
	return accumulator;
}

template <typename Arithmetic>
template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<A>::value, A>::type
arithmetic_reducer<Arithmetic>::identity() const noexcept
{
	return A(Arithmetic::neutral());
}

template <typename Arithmetic>
template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<A>::value, A>::type
arithmetic_reducer<Arithmetic>::identity() const noexcept
{
	using part_type = typename A::value_type;
	return A(part_type(Arithmetic::neutral()), part_type(0));
}

} // namespace portable
} // namespace rexlib
