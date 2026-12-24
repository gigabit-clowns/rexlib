// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <rexlib/backends/portable/programs/reduction/logsumexp_reducer.hpp>

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Run kernel of a reduction that sums exponentials, evaluating them
 * in vector form.
 *
 * It is the kernel @ref run_reduction_vector_loop takes, made from the
 * element kernel of a @ref portable::logsumexp_reducer. It folds what that
 * kernel does, with the exponential of an element below the largest one
 * evaluated in runs.
 *
 * A run into one accumulator takes the largest element of a block of
 * elements first, then sums the exponentials relative to it over several
 * lanes, so the sum is grouped otherwise than one element after another. A
 * strip folds each accumulator one element after another. A block whose
 * largest element is not finite is folded by the reducer alone.
 *
 * @tparam Kernel The element kernel. It gives the members that are called
 * once per output, and its one accumulator is a
 * @ref portable::logsumexp_accumulator of @p T.
 * @tparam T The type the input is computed in, float or double.
 *
 * @see exponential_sum_kernel_factory
 */
template <typename Kernel, typename T>
class exponential_sum_run_kernel
	: public Kernel
{
public:
	/// The accumulator of an output.
	using accumulator_type = portable::logsumexp_accumulator<T>;

	/**
	 * @brief Construct the kernel over a value-initialized element kernel.
	 */
	exponential_sum_run_kernel();

	/**
	 * @brief Fold a run of consecutive elements into one accumulator.
	 *
	 * @tparam In The element type of the input.
	 * @tparam Stride The resolved inner stride of the reduced layout.
	 * @param accumulators Pointer to the accumulator.
	 * @param inputs Pointer to the first element of the run.
	 * @param strides How far one step along the run moves the input.
	 * @param count How many elements the run holds.
	 */
	template <typename In, typename Stride>
	void combine_run(
		const std::tuple<accumulator_type*> &accumulators,
		const std::tuple<const In*> &inputs,
		const std::tuple<Stride> &strides,
		std::size_t count
	) const;

	/**
	 * @brief Fold a run of the reduced space into every accumulator of a
	 * strip.
	 *
	 * @tparam In The element type of the input.
	 * @tparam KeptStride The resolved inner stride of the kept layout.
	 * @tparam ReducedStride The resolved inner stride of the reduced layout.
	 * @param accumulators Pointer to the first accumulator of the strip.
	 * @param inputs Pointer to the first element of the run.
	 * @param kept_strides How far one step along the strip moves the input.
	 * @param reduced_strides How far one step along the run moves it.
	 * @param width How many outputs the strip covers.
	 * @param count How many elements of the reduced space the run holds.
	 */
	template <typename In, typename KeptStride, typename ReducedStride>
	void combine_strip(
		const std::tuple<accumulator_type*> &accumulators,
		const std::tuple<const In*> &inputs,
		const std::tuple<KeptStride> &kept_strides,
		const std::tuple<ReducedStride> &reduced_strides,
		std::size_t width,
		std::size_t count
	) const;

private:
	void combine_block(
		accumulator_type &accumulator,
		T *values,
		std::size_t count
	) const;

	template <typename In, typename KeptStride>
	void combine_strip_block(
		accumulator_type *accumulators,
		const In *input,
		KeptStride kept_stride,
		std::ptrdiff_t reduced_stride,
		std::size_t width,
		std::size_t count
	) const;

	static T find_largest(T largest, const T *values, std::size_t count)
		noexcept;

	static double sum(const T *values, std::size_t count) noexcept;

	unary_run_function<T> m_exp;
};

} // namespace cpu
} // namespace rexlib

#include "exponential_sum_run_kernel.inl"
