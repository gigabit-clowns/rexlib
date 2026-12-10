// SPDX-License-Identifier: GPL-3.0-only

#include "is_finite_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<T>::value, bool>::type
is_finite_functor::operator()(T x) const noexcept
{
	using std::isfinite;
	return isfinite(x);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<T>::value, bool>::type
is_finite_functor::operator()(const T &x) const noexcept
{
	using std::isfinite;
	return isfinite(x.real()) && isfinite(x.imag());
}

} // namespace portable
} // namespace rexlib
