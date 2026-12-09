// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "value_domain.hpp"

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <cstdint>
#include <random>

namespace rexlib
{

class execution_context;

namespace cuda
{

/**
 * @brief Draw the values of arrays from a seed.
 *
 * The values of an array are distinct wherever its domain and its type hold
 * as many values as it has elements: integers are drawn without
 * replacement, and reals one from each of as many equal parts of the
 * interval, in an order drawn too. Otherwise values repeat, as they must
 * for booleans or for many half precision values.
 *
 * An automatic domain is {0, 1} for booleans, an interval around zero (from
 * zero for unsigned types) at least as wide as the number of elements for
 * the other integers, and [-8, 8] for floating point types. Any domain is
 * restricted to the range of the type.
 *
 * A notable domain is not drawn: its values (see @ref list_notable_reals
 * and @ref list_notable_integers) are handed out in their order, over and
 * over, along the elements of the array. A complex array takes every pair
 * of them, the imaginary part varying fastest.
 *
 * The draws map the output of `std::mt19937_64` to values without the
 * distributions of the standard library, so a seed gives the same values
 * with every implementation of it. Successive draws continue the sequence.
 */
class value_drawer
{
public:
	/**
	 * @brief Construct a drawer.
	 *
	 * @param seed The seed of its sequence.
	 */
	explicit value_drawer(std::uint64_t seed);

	value_drawer(const value_drawer &other) = delete;
	value_drawer(value_drawer &&other) = delete;
	~value_drawer() = default;

	value_drawer& operator=(const value_drawer &other) = delete;
	value_drawer& operator=(value_drawer &&other) = delete;

	/**
	 * @brief Draw a contiguous array in host memory.
	 *
	 * Integers are drawn as 64 bit integers and reals as double precision
	 * values, then converted to the type by a copy on @p context. A complex
	 * array has its two parts drawn as two real arrays.
	 *
	 * @param type The element type.
	 * @param extents The extents.
	 * @param domain The values to draw from.
	 * @param context The context whose host memory holds the result and
	 * which converts the values.
	 * @return array The array.
	 * @throws std::invalid_argument If @p type is not an element type, if
	 * the domain holds no value of an integer type, or if a notable domain
	 * holds no value for an array that has elements.
	 */
	array draw(
		numerical_type type,
		span<const std::size_t> extents,
		const value_domain &domain,
		const execution_context &context
	);

private:
	std::mt19937_64 m_engine;

	array draw_real(
		numerical_type type,
		span<const std::size_t> extents,
		const value_domain &domain,
		const execution_context &context
	);
	array draw_integer(
		numerical_type type,
		span<const std::size_t> extents,
		const value_domain &domain,
		const execution_context &context
	);
	array draw_complex(
		numerical_type type,
		span<const std::size_t> extents,
		const value_domain &domain,
		const execution_context &context
	);
};

} // namespace cuda
} // namespace rexlib
