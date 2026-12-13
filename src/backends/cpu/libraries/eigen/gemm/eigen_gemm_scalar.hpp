// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "wrapping_uint16.hpp"

#include <cstdint>

namespace rexlib
{
namespace cpu
{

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
