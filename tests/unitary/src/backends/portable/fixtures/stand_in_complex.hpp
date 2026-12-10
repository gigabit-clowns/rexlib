// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cmath>

namespace rexlib
{
namespace test
{

/**
 * @brief A complex number that is not the standard library's.
 *
 * Stands in for the complex type of a backend whose kernels cannot use
 * `std::complex`. It is unrelated to it and its functions live in this
 * namespace, so portable code that names `std::complex`, or that qualifies
 * a call such as `std::conj`, does not compile with it.
 *
 * @tparam T The type of its parts.
 */
template <typename T>
class stand_in_complex
{
public:
	using value_type = T;

	constexpr stand_in_complex(T real, T imag) noexcept
		: m_real(real)
		, m_imag(imag)
	{
	}

	constexpr T real() const noexcept
	{
		return m_real;
	}

	constexpr T imag() const noexcept
	{
		return m_imag;
	}

private:
	T m_real;
	T m_imag;

};

template <typename T>
constexpr bool operator==(
	const stand_in_complex<T> &x,
	const stand_in_complex<T> &y
) noexcept
{
	return x.real() == y.real() && x.imag() == y.imag();
}

template <typename T>
constexpr bool operator!=(
	const stand_in_complex<T> &x,
	const stand_in_complex<T> &y
) noexcept
{
	return !(x == y);
}

template <typename T>
constexpr stand_in_complex<T> conj(const stand_in_complex<T> &x) noexcept
{
	return stand_in_complex<T>(x.real(), -x.imag());
}

template <typename T>
constexpr stand_in_complex<T> operator-(const stand_in_complex<T> &x) noexcept
{
	return stand_in_complex<T>(-x.real(), -x.imag());
}

template <typename T>
constexpr stand_in_complex<T> operator+(
	const stand_in_complex<T> &x,
	const stand_in_complex<T> &y
) noexcept
{
	return stand_in_complex<T>(x.real() + y.real(), x.imag() + y.imag());
}

template <typename T>
constexpr stand_in_complex<T> operator-(
	const stand_in_complex<T> &x,
	const stand_in_complex<T> &y
) noexcept
{
	return stand_in_complex<T>(x.real() - y.real(), x.imag() - y.imag());
}

template <typename T>
constexpr stand_in_complex<T> operator*(
	const stand_in_complex<T> &x,
	const stand_in_complex<T> &y
) noexcept
{
	return stand_in_complex<T>(
		x.real() * y.real() - x.imag() * y.imag(),
		x.real() * y.imag() + x.imag() * y.real()
	);
}

template <typename T>
constexpr stand_in_complex<T> operator/(
	const stand_in_complex<T> &x,
	T y
) noexcept
{
	return stand_in_complex<T>(x.real() / y, x.imag() / y);
}

template <typename T>
constexpr stand_in_complex<T> operator/(
	const stand_in_complex<T> &x,
	const stand_in_complex<T> &y
) noexcept
{
	return (x * conj(y)) / (y.real() * y.real() + y.imag() * y.imag());
}

template <typename T>
T abs(const stand_in_complex<T> &x) noexcept
{
	return std::hypot(x.real(), x.imag());
}

template <typename T>
stand_in_complex<T> exp(const stand_in_complex<T> &x) noexcept
{
	const T modulus = std::exp(x.real());
	return stand_in_complex<T>(
		modulus * std::cos(x.imag()),
		modulus * std::sin(x.imag())
	);
}

template <typename T>
stand_in_complex<T> log(const stand_in_complex<T> &x) noexcept
{
	return stand_in_complex<T>(
		std::log(abs(x)),
		std::atan2(x.imag(), x.real())
	);
}

template <typename T>
stand_in_complex<T> log10(const stand_in_complex<T> &x) noexcept
{
	return log(x) / std::log(T(10));
}

template <typename T>
stand_in_complex<T> sqrt(const stand_in_complex<T> &x) noexcept
{
	const T modulus = std::sqrt(abs(x));
	const T argument = std::atan2(x.imag(), x.real()) / T(2);
	return stand_in_complex<T>(
		modulus * std::cos(argument),
		modulus * std::sin(argument)
	);
}

template <typename T>
stand_in_complex<T> pow(
	const stand_in_complex<T> &x,
	const stand_in_complex<T> &y
) noexcept
{
	return exp(y * log(x));
}

} // namespace test
} // namespace rexlib
