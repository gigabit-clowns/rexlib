// SPDX-License-Identifier: GPL-3.0-only

#include "ordering.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_floating_point<T>::value, T>::type
maximum_of(T x, T y) noexcept
{
	return x < y ? y : x;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_floating_point<T>::value, T>::type
maximum_of(T x, T y) noexcept
{
	using std::isnan;

	if (isnan(x))
	{
		return x;
	}
	if (isnan(y))
	{
		return y;
	}

	return x < y ? y : x;
}

REXLIB_PORTABLE_FUNCTION inline
bool maximum_of(bool x, bool y) noexcept
{
	return x || y;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_floating_point<T>::value, T>::type
minimum_of(T x, T y) noexcept
{
	return y < x ? y : x;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_floating_point<T>::value, T>::type
minimum_of(T x, T y) noexcept
{
	using std::isnan;

	if (isnan(x))
	{
		return x;
	}
	if (isnan(y))
	{
		return y;
	}

	return y < x ? y : x;
}

REXLIB_PORTABLE_FUNCTION inline
bool minimum_of(bool x, bool y) noexcept
{
	return x && y;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_floating_point<T>::value, bool>::type
exceeds(T x, T y) noexcept
{
	return y < x;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_floating_point<T>::value, bool>::type
exceeds(T x, T y) noexcept
{
	using std::isnan;

	if (isnan(x))
	{
		return !isnan(y);
	}
	if (isnan(y))
	{
		return false;
	}

	return y < x;
}

REXLIB_PORTABLE_FUNCTION inline
bool exceeds(bool x, bool y) noexcept
{
	return x && !y;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_floating_point<T>::value, bool>::type
precedes(T x, T y) noexcept
{
	return x < y;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_floating_point<T>::value, bool>::type
precedes(T x, T y) noexcept
{
	using std::isnan;

	if (isnan(x))
	{
		return !isnan(y);
	}
	if (isnan(y))
	{
		return false;
	}

	return x < y;
}

REXLIB_PORTABLE_FUNCTION inline
bool precedes(bool x, bool y) noexcept
{
	return !x && y;
}

} // namespace portable
} // namespace rexlib
