// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"
#include "../../numerical/is_complex_value.hpp"

#include <cstddef>
#include <type_traits>

namespace rexlib
{
namespace portable
{

/**
 * @brief One of the evenly spaced samples of a segment.
 *
 * Computes for one element what the `linspace` operation computes for
 * each. It holds the parameters of the operation and takes the position of
 * the element.
 *
 * @tparam T The type the elements are computed in, a floating point or a
 * complex one.
 */
template <typename T>
class linspace_functor
{
public:
	/**
	 * @brief Construct the functor of the samples of a segment.
	 *
	 * The spacing is the length of the segment divided by the number of
	 * intervals the samples leave: one less than the samples when the
	 * stop is one of them, and as many as the samples otherwise.
	 *
	 * @param start The first sample.
	 * @param stop The end of the segment.
	 * @param count The number of samples.
	 * @param endpoint Whether the stop is itself a sample.
	 */
	REXLIB_PORTABLE_FUNCTION
	linspace_functor(
		T start,
		T stop,
		std::size_t count,
		bool endpoint
	) noexcept;

	/**
	 * @brief Compute the sample at a position.
	 *
	 * @param index The position of the sample, from zero.
	 * @return T The start plus the position times the spacing. The sample
	 * meant to land on the stop is the stop itself, so that the far end
	 * of the segment is exact whatever the spacing rounds to. The single
	 * sample of a segment with one is the start.
	 */
	REXLIB_PORTABLE_FUNCTION
	T operator()(std::size_t index) const noexcept;

private:
	/**
	 * @brief The number of intervals the samples leave, at least one.
	 */
	REXLIB_PORTABLE_FUNCTION
	static std::size_t interval_count(
		std::size_t count,
		bool endpoint
	) noexcept;

	/**
	 * @brief A count as a floating point element.
	 */
	template <typename U = T>
	REXLIB_PORTABLE_FUNCTION
	static typename std::enable_if<!is_complex_value<U>::value, U>::type
	to_element(std::size_t count) noexcept;

	/**
	 * @brief A count as a complex element, built from its two parts.
	 */
	template <typename U = T>
	REXLIB_PORTABLE_FUNCTION
	static typename std::enable_if<is_complex_value<U>::value, U>::type
	to_element(std::size_t count) noexcept;

	T m_start;
	T m_step;
	T m_stop;
	std::size_t m_stop_index;
};

} // namespace portable
} // namespace rexlib

#include "linspace_functor.inl"
