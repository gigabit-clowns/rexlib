// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/libraries/eigen/gemm/eigen_gemm_scalar.hpp>

namespace rexlib
{
namespace cpu
{

inline
wrapping_uint16& wrapping_uint16::operator+=(wrapping_uint16 other) noexcept
{
	return *this = *this + other;
}

inline
wrapping_uint16& wrapping_uint16::operator-=(wrapping_uint16 other) noexcept
{
	return *this = *this - other;
}

inline
wrapping_uint16& wrapping_uint16::operator*=(wrapping_uint16 other) noexcept
{
	return *this = *this * other;
}

inline
wrapping_uint16 operator+(wrapping_uint16 x, wrapping_uint16 y) noexcept
{
	return wrapping_uint16(
		static_cast<int>(
			static_cast<std::uint16_t>(
				static_cast<unsigned>(x.value) + y.value
			)
		)
	);
}

inline
wrapping_uint16 operator-(wrapping_uint16 x, wrapping_uint16 y) noexcept
{
	return wrapping_uint16(
		static_cast<int>(
			static_cast<std::uint16_t>(
				static_cast<unsigned>(x.value) - y.value
			)
		)
	);
}

inline
wrapping_uint16 operator-(wrapping_uint16 x) noexcept
{
	return wrapping_uint16(0) - x;
}

inline
wrapping_uint16 operator*(wrapping_uint16 x, wrapping_uint16 y) noexcept
{
	return wrapping_uint16(
		static_cast<int>(
			static_cast<std::uint16_t>(
				static_cast<unsigned>(x.value) * y.value
			)
		)
	);
}

inline
bool operator==(wrapping_uint16 x, wrapping_uint16 y) noexcept
{
	return x.value == y.value;
}

inline
bool operator!=(wrapping_uint16 x, wrapping_uint16 y) noexcept
{
	return x.value != y.value;
}

} // namespace cpu
} // namespace rexlib
