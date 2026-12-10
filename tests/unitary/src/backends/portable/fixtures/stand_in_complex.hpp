// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cmath>
#include <complex>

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

namespace detail
{

/**
 * @brief The standard library's complex number of the same parts.
 *
 * Only the functions below use it, to compute what they return: nothing
 * converts a stand_in_complex to it or from it implicitly.
 */
template <typename T>
std::complex<T> to_standard(const stand_in_complex<T> &x) noexcept
{
	return std::complex<T>(x.real(), x.imag());
}

template <typename T>
stand_in_complex<T> from_standard(const std::complex<T> &x) noexcept
{
	return stand_in_complex<T>(x.real(), x.imag());
}

} // namespace detail

template <typename T>
T arg(const stand_in_complex<T> &x) noexcept
{
	return std::arg(detail::to_standard(x));
}

template <typename T>
stand_in_complex<T> exp(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::exp(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> log(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::log(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> log10(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::log10(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> sqrt(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::sqrt(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> sin(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::sin(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> cos(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::cos(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> tan(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::tan(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> asin(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::asin(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> acos(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::acos(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> atan(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::atan(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> sinh(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::sinh(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> cosh(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::cosh(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> tanh(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::tanh(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> asinh(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::asinh(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> acosh(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::acosh(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> atanh(const stand_in_complex<T> &x) noexcept
{
	return detail::from_standard(std::atanh(detail::to_standard(x)));
}

template <typename T>
stand_in_complex<T> pow(
	const stand_in_complex<T> &x,
	const stand_in_complex<T> &y
) noexcept
{
	return detail::from_standard(
		std::pow(detail::to_standard(x), detail::to_standard(y))
	);
}

} // namespace test
} // namespace rexlib
