// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../annotations.hpp"

#include <cstdint>

namespace rexlib
{
namespace portable
{

/**
 * @brief Estimate the square root of an integer, for an exact rule to
 * settle.
 *
 * Below 2^32 the estimate is taken in single precision, from a 32 bit
 * integer, and rounded to an integer in single precision. From 2^32 on it
 * is taken in double precision.
 *
 * @param value The integer. At most 2^62.
 * @return std::uint64_t The square root, rounded to an integer from a
 * value within a relative 2^-23 of it below 2^32, and 2^-52 above: off by
 * one at most.
 */
REXLIB_PORTABLE_FUNCTION
std::uint64_t estimate_square_root(std::uint64_t value) noexcept;

} // namespace portable
} // namespace rexlib

#include "square_root_estimate.inl"
