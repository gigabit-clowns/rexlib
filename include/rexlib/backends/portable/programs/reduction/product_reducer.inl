// SPDX-License-Identifier: GPL-3.0-only

#include "product_reducer.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename A, typename T>
REXLIB_PORTABLE_FUNCTION inline
A product_reducer::lift(T value) const noexcept
{
	return static_cast<A>(value);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A product_reducer::merge(A accumulator, A other) const noexcept
{
	return product_of(accumulator, other);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A product_reducer::finalize(A accumulator, std::size_t /*count*/) const noexcept
{
	return accumulator;
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<A>::value, A>::type
product_reducer::identity() const noexcept
{
	return A(1);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<A>::value, A>::type
product_reducer::identity() const noexcept
{
	using part_type = typename A::value_type;
	return A(part_type(1), part_type(0));
}

} // namespace portable
} // namespace rexlib
