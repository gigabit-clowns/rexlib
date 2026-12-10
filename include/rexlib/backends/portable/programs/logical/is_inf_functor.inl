// SPDX-License-Identifier: GPL-3.0-only

#include "is_inf_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<T>::value, bool>::type
is_inf_functor::operator()(T x) const noexcept
{
	using std::isinf;
	return isinf(x);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<T>::value, bool>::type
is_inf_functor::operator()(const T &x) const noexcept
{
	using std::isinf;
	return isinf(x.real()) || isinf(x.imag());
}

} // namespace portable
} // namespace rexlib
