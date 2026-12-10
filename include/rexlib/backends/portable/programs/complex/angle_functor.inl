// SPDX-License-Identifier: GPL-3.0-only

#include "angle_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<T>::value, T>::type
angle_functor::operator()(T x) const noexcept
{
	using std::isnan;
	using std::signbit;
	if (isnan(x))
	{
		return x;
	}
	return signbit(x) ? T(3.1415926535897932384626433832795) : T(0);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	is_complex_value<T>::value,
	typename T::value_type
>::type
angle_functor::operator()(const T &x) const noexcept
{
	return arg(x);
}

} // namespace portable
} // namespace rexlib
