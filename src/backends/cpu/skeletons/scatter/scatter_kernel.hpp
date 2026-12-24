// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include <rexlib/core/platform/attributes.hpp>

#include <cstddef>
#include <cstdint>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Run kernel accumulating an addend into the element of a line that
 * its position names.
 *
 * Every element of a run has an addend, the position of the addend and a
 * line of the result, of n elements. The position names the element of the
 * line that @ref portable::along_axis_position gives. The addend is
 * accumulated into it through @ref portable::accumulate, and the element is
 * stored before the next one of the run is taken. So the addends of a run
 * that share an element are accumulated in the order of the run.
 *
 * A stored element is read back as the accumulator of the addends up to
 * it, so the reducer's accumulator is the compute type of the result, and
 * its `finalize` is not called.
 *
 * @tparam Reducer The reducer, as @ref portable::sum_reducer is.
 */
template <typename Reducer>
class scatter_kernel
{
public:
	/**
	 * @brief Construct the kernel.
	 *
	 * @param stride The stride of a line of the result, in elements.
	 * @param extent The number n of elements of a line, at least one.
	 */
	scatter_kernel(std::ptrdiff_t stride, std::size_t extent) noexcept;

	/**
	 * @brief Accumulate a run of addends.
	 *
	 * @param pointers The first element of the line of the first addend,
	 * the first addend and its position.
	 * @param strides The steps from an element of the run to the next of
	 * the first element of the line, of the addend and of the position, in
	 * elements.
	 * @param count The number of elements of the run.
	 */
	template <
		typename T,
		typename LineStride,
		typename AddendStride,
		typename PositionStride
	>
	void operator()(
		const std::tuple<T*, const T*, const std::int64_t*> &pointers,
		const std::tuple<LineStride, AddendStride, PositionStride> &strides,
		std::size_t count
	) const noexcept;

	/**
	 * @brief Accumulate a run of addends that share one position.
	 *
	 * @param pointers The first element of the line of the first addend,
	 * the first addend and the position.
	 * @param strides The steps from an element of the run to the next of
	 * the first element of the line and of the addend, in elements.
	 * @param count The number of elements of the run, at least one.
	 */
	template <typename T, typename LineStride, typename AddendStride>
	void operator()(
		const std::tuple<T*, const T*, const std::int64_t*> &pointers,
		const std::tuple<
			LineStride,
			AddendStride,
			broadcasting_stride_tag
		> &strides,
		std::size_t count
	) const noexcept;

private:
	template <typename T>
	void accumulate(T *target, const T *addend) const noexcept;

	REXLIB_NO_UNIQUE_ADDRESS Reducer m_reducer;
	std::ptrdiff_t m_stride;
	std::int64_t m_extent;
};

} // namespace cpu
} // namespace rexlib

#include "scatter_kernel.inl"
