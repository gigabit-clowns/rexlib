// SPDX-License-Identifier: GPL-3.0-only

#include "is_nan_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<T>::value, bool>::type
is_nan_functor::operator()(T x) const noexcept
{
	using std::isnan;
	return isnan(x);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<T>::value, bool>::type
is_nan_functor::operator()(const T &x) const noexcept
{
	using std::isnan;
	return isnan(x.real()) || isnan(x.imag());
}

} // namespace portable
} // namespace rexlib
