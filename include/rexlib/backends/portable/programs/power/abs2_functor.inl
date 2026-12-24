// SPDX-License-Identifier: GPL-3.0-only

#include "abs2_functor.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<T>::value, T>::type
abs2_functor::operator()(T x) const noexcept
{
	return product_of(x, x);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	is_complex_value<T>::value,
	typename T::value_type
>::type
abs2_functor::operator()(const T &x) const noexcept
{
	const auto real = x.real();
	const auto imag = x.imag();

	return real * real + imag * imag;
}

} // namespace portable
} // namespace rexlib
