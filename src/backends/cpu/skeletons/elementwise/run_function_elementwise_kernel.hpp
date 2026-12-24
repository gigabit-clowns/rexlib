// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>
#include <tuple>
#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Run kernel made from a function over contiguous elements.
 *
 * It is the kernel @ref run_elementwise_vector_loop takes. An operand that
 * is contiguous along the run is handed to the function where it lies. The
 * others go through a buffer a block at a time: the inputs are gathered into
 * it before the function, and the outputs scattered from it after. An output
 * may be one of the inputs.
 *
 * @tparam Function The function, invoked with a pointer to the elements of
 * each operand, all of one type, the outputs first, and the number of
 * elements.
 *
 * @see elementary_kernel_factory
 */
template <typename Function>
class run_function_elementwise_kernel
{
public:
	/**
	 * @brief Construct the kernel of a function.
	 *
	 * @param function The function.
	 */
	explicit run_function_elementwise_kernel(Function function) noexcept;

	/**
	 * @brief Compute a run.
	 *
	 * @tparam T The element type of the operands.
	 * @tparam Pointers The pointers of the other operands, to a mutable T
	 * for an output and to a const one for an input.
	 * @tparam Strides The resolved stride of each operand: a stride tag or
	 * a `std::ptrdiff_t`.
	 * @param pointers The pointer of each operand at the first element, the
	 * outputs first.
	 * @param strides How far one element moves each operand.
	 * @param count The number of elements of the run.
	 */
	template <typename T, typename... Pointers, typename... Strides>
	void operator()(
		const std::tuple<T*, Pointers...> &pointers,
		const std::tuple<Strides...> &strides,
		std::size_t count
	) const;

private:
	template <
		typename T,
		typename... Pointers,
		typename... Strides,
		std::size_t... Is
	>
	void run(
		const std::tuple<T*, Pointers...> &pointers,
		const std::tuple<Strides...> &strides,
		std::size_t count,
		std::index_sequence<Is...> operand_indices
	) const;

	Function m_function;
};

} // namespace cpu
} // namespace rexlib

#include "run_function_elementwise_kernel.inl"
