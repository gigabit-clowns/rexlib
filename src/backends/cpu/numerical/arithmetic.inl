// SPDX-License-Identifier: GPL-3.0-only

#include "arithmetic.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
T sum_of(T x, T y) noexcept
{
	return static_cast<T>(x + y);
}

inline
bool sum_of(bool x, bool y) noexcept
{
	return x || y;
}

template <typename T>
inline
T difference_of(T x, T y) noexcept
{
	return static_cast<T>(x - y);
}

inline
bool difference_of(bool x, bool y) noexcept
{
	return x != y;
}

template <typename T>
inline
T product_of(T x, T y) noexcept
{
	return static_cast<T>(x * y);
}

inline
bool product_of(bool x, bool y) noexcept
{
	return x && y;
}

template <typename T>
inline
T conjugated_product_of(T x, T y) noexcept
{
	return product_of(x, y);
}

template <typename T>
inline
std::complex<T> conjugated_product_of(
	const std::complex<T> &x,
	const std::complex<T> &y
) noexcept
{
	return std::conj(x) * y;
}

} // namespace cpu
} // namespace rexlib
