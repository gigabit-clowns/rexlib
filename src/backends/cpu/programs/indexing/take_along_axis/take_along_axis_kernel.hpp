// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>
#include <cstdint>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Run kernel taking an element of a line at the position it is
 * handed.
 *
 * Every element of a run has a line of n values, a position in it and a
 * result. A position i below zero counts from the end of the line, as
 * i + n. A position that is still outside [0, n) takes the nearest end of
 * the line.
 *
 * @see ops::take_along_axis_operation
 */
class take_along_axis_kernel
{
public:
	/**
	 * @brief Construct the kernel.
	 *
	 * @param stride The stride of a line, in elements.
	 * @param extent The number n of elements of a line, at least one.
	 */
	take_along_axis_kernel(std::ptrdiff_t stride, std::size_t extent) noexcept;

	/**
	 * @brief Take a run of elements.
	 *
	 * @param pointers The first result of the run, the first element of
	 * its line and its position.
	 * @param strides The steps from an element of the run to the next of
	 * the result, of the first element of the line and of the position, in
	 * elements.
	 * @param count The number of elements of the run.
	 */
	template <
		typename T,
		typename ResultStride,
		typename LineStride,
		typename PositionStride
	>
	void operator()(
		const std::tuple<T*, const T*, const std::int64_t*> &pointers,
		const std::tuple<ResultStride, LineStride, PositionStride> &strides,
		std::size_t count
	) const noexcept;

private:
	std::ptrdiff_t m_stride;
	std::int64_t m_extent;
};

} // namespace cpu
} // namespace rexlib

#include "take_along_axis_kernel.inl"
