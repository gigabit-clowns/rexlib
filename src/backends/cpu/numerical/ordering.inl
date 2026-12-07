// SPDX-License-Identifier: GPL-3.0-only

#include "ordering.hpp"

#include <cmath>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
typename std::enable_if<!std::is_floating_point<T>::value, T>::type
maximum_of(T x, T y) noexcept
{
	return x < y ? y : x;
}

template <typename T>
inline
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

inline
bool maximum_of(bool x, bool y) noexcept
{
	return x || y;
}

template <typename T>
inline
typename std::enable_if<!std::is_floating_point<T>::value, T>::type
minimum_of(T x, T y) noexcept
{
	return y < x ? y : x;
}

template <typename T>
inline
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

inline
bool minimum_of(bool x, bool y) noexcept
{
	return x && y;
}

template <typename T>
inline
typename std::enable_if<!std::is_floating_point<T>::value, bool>::type
exceeds(T x, T y) noexcept
{
	return y < x;
}

template <typename T>
inline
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

inline
bool exceeds(bool x, bool y) noexcept
{
	return x && !y;
}

template <typename T>
inline
typename std::enable_if<!std::is_floating_point<T>::value, bool>::type
exceeds_branchless(T x, T y) noexcept
{
	return exceeds(x, y);
}

template <typename T>
inline
typename std::enable_if<std::is_floating_point<T>::value, bool>::type
exceeds_branchless(T x, T y) noexcept
{
	using std::isgreater;
	using std::isnan;

	const unsigned is_greater = isgreater(x, y);
	const unsigned is_first_nan = isnan(x);
	const unsigned is_second_number = !isnan(y);
	return (is_greater | (is_first_nan & is_second_number)) != 0U;
}

template <typename T>
inline
typename std::enable_if<!std::is_floating_point<T>::value, bool>::type
precedes(T x, T y) noexcept
{
	return x < y;
}

template <typename T>
inline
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

inline
bool precedes(bool x, bool y) noexcept
{
	return !x && y;
}

} // namespace cpu
} // namespace rexlib
