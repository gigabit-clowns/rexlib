// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstdint>

namespace rexlib
{
namespace cpu
{

/**
 * @brief A `std::uint16_t` whose sum and product wrap: each multiplies and
 * adds in `unsigned`, where a `std::uint16_t` promotes to `int`, whose
 * product of two values past 46340 overflows.
 *
 * It holds the value alone, so an array of `std::uint16_t` is read through
 * a pointer to it.
 */
struct wrapping_uint16
{
	/// The value.
	// NOLINTNEXTLINE(misc-non-private-member-variables-in-classes)
	std::uint16_t value;

	wrapping_uint16() = default;

	/**
	 * @brief Make the value an integer wraps to.
	 *
	 * @param x The integer.
	 */
	constexpr wrapping_uint16(int x) noexcept
		: value(static_cast<std::uint16_t>(x))
	{
	}

	/**
	 * @brief Add a value, wrapping.
	 *
	 * @param other The value added.
	 * @return wrapping_uint16& This value.
	 */
	wrapping_uint16& operator+=(wrapping_uint16 other) noexcept;

	/**
	 * @brief Subtract a value, wrapping.
	 *
	 * @param other The value subtracted.
	 * @return wrapping_uint16& This value.
	 */
	wrapping_uint16& operator-=(wrapping_uint16 other) noexcept;

	/**
	 * @brief Multiply by a value, wrapping.
	 *
	 * @param other The factor.
	 * @return wrapping_uint16& This value.
	 */
	wrapping_uint16& operator*=(wrapping_uint16 other) noexcept;
};

/**
 * @brief The wrapped sum of two values.
 *
 * @param x The first value.
 * @param y The second value.
 * @return wrapping_uint16 The sum.
 */
wrapping_uint16 operator+(wrapping_uint16 x, wrapping_uint16 y) noexcept;

/**
 * @brief The wrapped difference of two values.
 *
 * @param x The first value.
 * @param y The value subtracted.
 * @return wrapping_uint16 The difference.
 */
wrapping_uint16 operator-(wrapping_uint16 x, wrapping_uint16 y) noexcept;

/**
 * @brief The wrapped negation of a value.
 *
 * @param x The value.
 * @return wrapping_uint16 The negation.
 */
wrapping_uint16 operator-(wrapping_uint16 x) noexcept;

/**
 * @brief The wrapped product of two values.
 *
 * @param x The first value.
 * @param y The second value.
 * @return wrapping_uint16 The product.
 */
wrapping_uint16 operator*(wrapping_uint16 x, wrapping_uint16 y) noexcept;

/**
 * @brief Compare two values.
 *
 * @param x The first value.
 * @param y The second value.
 * @return true If they are equal.
 */
bool operator==(wrapping_uint16 x, wrapping_uint16 y) noexcept;

/**
 * @brief Compare two values.
 *
 * @param x The first value.
 * @param y The second value.
 * @return true If they differ.
 */
bool operator!=(wrapping_uint16 x, wrapping_uint16 y) noexcept;

/**
 * @brief The scalar Eigen multiplies matrices of an element type in: one
 * of the same width whose sums and products are defined for every value
 * and have the bits of the result wrapped to the element type.
 *
 * - `std::int32_t` and `std::int64_t` compute in their unsigned
 *   counterparts.
 * - `std::uint16_t` computes in wrapping_uint16.
 * - Every other type computes in itself.
 *
 * A type and the one it computes in may alias each other, so the operands
 * are read through a pointer to it.
 *
 * @tparam T The element type of the three operands, one is_eigen_scalar
 * admits.
 */
template <typename T>
struct eigen_gemm_scalar
{
	/// The scalar Eigen computes in.
	using type = T;
};

template <>
struct eigen_gemm_scalar<std::int32_t>
{
	using type = std::uint32_t;
};

template <>
struct eigen_gemm_scalar<std::int64_t>
{
	using type = std::uint64_t;
};

template <>
struct eigen_gemm_scalar<std::uint16_t>
{
	using type = wrapping_uint16;
};

} // namespace cpu
} // namespace rexlib

#include <backends/cpu/libraries/eigen/gemm/eigen_gemm_scalar.inl>
