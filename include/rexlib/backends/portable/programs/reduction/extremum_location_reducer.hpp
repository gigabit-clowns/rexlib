// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "extremum.hpp"

#include "../../annotations.hpp"

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace portable
{

/**
 * @brief The accumulator of where an extremum lies: the extremum met so far
 * and its index.
 *
 * @tparam T The type the input is computed in.
 */
template <typename T>
struct extremum_location
{
	/// The type the input is computed in.
	using value_type = T;

	/// The extremum met so far.
	T value;

	/// Its index within the reduced space.
	std::int64_t index;
};

/**
 * @brief The reducer of the index of the smallest or the largest element.
 *
 * A reducer as @ref sum_reducer describes them, for the reductions that
 * give the index of one of their elements, `argmin` and `argmax`. Its
 * `lift` takes the index of the element after the element.
 *
 * An element displaces the one held when it ranks strictly before it: for
 * the smallest by @ref precedes and for the largest by @ref exceeds, so a
 * NaN displaces any number and nothing displaces a NaN. Two elements
 * neither of which displaces the other tie, NaNs among themselves and
 * zeros of opposite signs included, and a tie goes to the smaller index.
 * The merge is therefore exactly associative and commutative: any grouping
 * and order give the same index.
 *
 * No identity, deliberately: an empty reduction has no such element, and
 * the shape rule of the operation rejects one, as NumPy does.
 *
 * @tparam Which The element whose index the reduction gives.
 */
template <extremum Which>
struct extremum_location_reducer
{
	/**
	 * @brief The type of the accumulator.
	 *
	 * @tparam Output The type the output is computed in. Not read: the
	 * output is an index.
	 * @tparam Input The type the input is computed in.
	 */
	template <typename Output, typename Input>
	using accumulator_type = extremum_location<Input>;

	/**
	 * @brief Make the accumulator of one element.
	 *
	 * @tparam A The accumulator type.
	 * @tparam T The type the element is computed in.
	 * @param value The element.
	 * @param index Its index within the reduced space.
	 * @return A The element and its index.
	 */
	template <typename A, typename T>
	REXLIB_PORTABLE_FUNCTION
	A lift(T value, std::int64_t index) const noexcept;

	/**
	 * @brief Fold two accumulators into one.
	 *
	 * @tparam A The accumulator type.
	 * @param accumulator The accumulator of some of the elements.
	 * @param other The accumulator of others.
	 * @return A @p other if its value displaces that of @p accumulator, or
	 * ties with it at a smaller index, and @p accumulator otherwise.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	A merge(A accumulator, A other) const noexcept;

	/**
	 * @brief Give the output from the accumulator of every element.
	 *
	 * @tparam A The accumulator type.
	 * @param accumulator The accumulator of the elements.
	 * @param count The number of elements. Not read.
	 * @return std::int64_t The index of the extremum.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	std::int64_t finalize(A accumulator, std::size_t count) const noexcept;

private:
	/**
	 * @brief Whether an element displaces the one held.
	 *
	 * @tparam T The type of the elements.
	 * @param candidate The element.
	 * @param held The element held.
	 * @return bool Whether @p candidate ranks strictly before @p held.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	static bool displaces(T candidate, T held) noexcept;
};

} // namespace portable
} // namespace rexlib

#include "extremum_location_reducer.inl"
