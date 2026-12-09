// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "value_domain.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief List the notable values of a boolean, character or integer type.
 *
 * They are the values where the arithmetic of the type changes regime, in
 * this order: the lowest value, -1, 0, 1 and the highest value of a signed
 * type; 0, 1 and the highest value of an unsigned one; false and true. A
 * value is compared with the bounds of the domain as an integer, so the
 * bounds of a 64 bit type are told from the doubles next to them.
 *
 * @param type The element type.
 * @param domain A notable domain.
 * @return std::vector<std::uint64_t> The values the domain holds, each as
 * the bits of the 64 bit integer of its signedness.
 * @throws std::invalid_argument If @p domain is not notable or @p type is
 * not a boolean, character or integer type.
 */
std::vector<std::uint64_t> list_notable_integers(
	numerical_type type,
	const value_domain &domain
);

/**
 * @brief List the notable values of a floating point type, or of each part
 * of a complex type.
 *
 * For a floating point type they are both zeros, and of either sign the
 * smallest subnormal value, the smallest normal one, 1, the largest finite
 * one and infinity, from the lowest to the highest, then a NaN. A part of
 * a complex element takes both zeros, 1 and infinity of either sign, and a
 * NaN: the values for which a complex operation has a result of a set
 * class. No interval holds a NaN, so only a domain no interval restricts
 * gives it.
 *
 * @param type The element type.
 * @param domain A notable domain.
 * @return std::vector<double> The values the domain holds, each exact in
 * the type.
 * @throws std::invalid_argument If @p domain is not notable or @p type is
 * not a floating point or complex type.
 */
std::vector<double> list_notable_reals(
	numerical_type type,
	const value_domain &domain
);

/**
 * @brief Count the notable values of an element type.
 *
 * A complex type has one for every pair of notable values of its parts.
 *
 * @param type The element type.
 * @param domain A notable domain.
 * @return std::size_t The count of values the domain holds.
 * @throws std::invalid_argument If @p domain is not notable or @p type is
 * not an element type.
 */
std::size_t count_notable_values(
	numerical_type type,
	const value_domain &domain
);

} // namespace cuda
} // namespace rexlib
