// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Run kernel dividing the exponential of each element, relative to
 * the largest one of its block, by the divisor of the block.
 *
 * It computes what @ref portable::softmax_map_functor says, in the
 * computation type of the value, which is that of the statistics. The
 * result element may be the value element.
 *
 * @tparam T The computation type of the value, float or double.
 */
template <typename T>
class softmax_map_kernel
{
public:
	/**
	 * @brief Construct the kernel.
	 */
	softmax_map_kernel();

	/**
	 * @brief Map a run.
	 *
	 * @param pointers The first result element, the first value and the
	 * statistics of the first value's block.
	 * @param strides The strides of the result, of the value and of the
	 * statistics, in elements.
	 * @param count The number of elements of the run.
	 */
	template <
		typename Out,
		typename In,
		typename Statistics,
		typename OutStride,
		typename InStride,
		typename StatisticsStride
	>
	void operator()(
		const std::tuple<Out*, const In*, const Statistics*> &pointers,
		const std::tuple<OutStride, InStride, StatisticsStride> &strides,
		std::size_t count
	) const;

private:
	/// The statistics of a run that lies in one block, read once.
	template <typename Statistics>
	class block_statistics
	{
	public:
		/// @param statistics The statistics of the block.
		explicit block_statistics(const Statistics &statistics) noexcept;

		/// The statistics of the block, for any element of the run.
		const Statistics &operator[](std::ptrdiff_t) const noexcept;

	private:
		Statistics m_statistics;
	};

	/**
	 * @brief Read the statistics of a run along which they are strided.
	 *
	 * @param statistics The statistics of the first element.
	 * @param stride The stride of the statistics, in elements.
	 * @return An iterator over the statistics of each element.
	 */
	template <typename Statistics, typename Stride>
	static auto read_statistics(const Statistics *statistics, Stride stride)
		noexcept;

	/**
	 * @brief Read the statistics of a run that lies in one block.
	 *
	 * They are copied, since a store to the result could otherwise alias
	 * them and make them be loaded again for each element.
	 *
	 * @param statistics The statistics of the block.
	 * @return The statistics of the block, for each element.
	 */
	template <typename Statistics>
	static block_statistics<Statistics> read_statistics(
		const Statistics *statistics,
		broadcasting_stride_tag
	) noexcept;

	unary_run_function<T> m_exp;
};

} // namespace cpu
} // namespace rexlib

#include "softmax_map_kernel.inl"
