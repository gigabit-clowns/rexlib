// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>

#include <backends/cpu/numerical/load_store.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Reduction kernel computing the logarithm of a sum of exponentials.
 *
 * It keeps two accumulators: the largest element met, and the sum of the
 * exponentials of the other elements relative to it. The result is the
 * largest element plus the `log1p` of the sum. No exponent is positive, so
 * no exponential overflows.
 *
 * The largest element is kept in the computation type of the input. The sum
 * is kept in double whatever that type is.
 *
 * An element below the largest one met adds its exponential, taken in the
 * computation type. When an element exceeds the largest one met, the sum is
 * rescaled to the new one in double. An element equal to the largest one
 * adds 1 to the sum and takes no exponential. An element that is not a
 * number makes the sum not a number. Merges are made in double.
 *
 * The identity is -inf with a sum of -1. It finalizes to -inf, and merging
 * it into other accumulators leaves them as they were.
 */
class logsumexp_kernel
{
public:
	/**
	 * @brief The largest element and the sum relative to it.
	 *
	 * @tparam Outputs type_list of the output element types.
	 * @tparam Inputs type_list of the input element types.
	 */
	template <typename Outputs, typename Inputs>
	struct accumulators
	{
		using type = type_list<
			typename element_compute_type<
				typename type_list_element<0, Inputs>::type
			>::type,
			double
		>;
	};

	/**
	 * @brief Start the accumulators from one element.
	 *
	 * @param largest The largest element.
	 * @param sum The sum relative to it.
	 * @param value The element.
	 */
	template <typename Accumulator, typename T>
	void seed(
		Accumulator &largest,
		double &sum,
		const T *value
	) const noexcept;

	/**
	 * @brief Add one element to the accumulators.
	 *
	 * @param largest The largest element.
	 * @param sum The sum relative to it.
	 * @param value The element.
	 */
	template <typename Accumulator, typename T>
	void combine(
		Accumulator &largest,
		double &sum,
		const T *value
	) const noexcept;

	/**
	 * @brief Add the elements of other accumulators to the accumulators.
	 *
	 * @param largest The largest element.
	 * @param sum The sum relative to it.
	 * @param other_largest The largest element of the others.
	 * @param other_sum The sum relative to it.
	 */
	template <typename Accumulator>
	void merge(
		Accumulator &largest,
		double &sum,
		const Accumulator &other_largest,
		const double &other_sum
	) const noexcept;

	/**
	 * @brief Write the logarithm of the sum of the exponentials.
	 *
	 * @param result The output element.
	 * @param largest The largest element.
	 * @param sum The sum relative to it.
	 * @param count The number of elements.
	 */
	template <typename U, typename Accumulator>
	void finalize(
		U *result,
		const Accumulator &largest,
		const double &sum,
		std::size_t count
	) const noexcept;

	/**
	 * @brief Set the accumulators to those of no element.
	 *
	 * @param largest The largest element.
	 * @param sum The sum relative to it.
	 */
	template <typename Accumulator>
	void identity(Accumulator &largest, double &sum) const noexcept;

private:
	template <typename Accumulator>
	static void absorb(
		Accumulator &largest,
		double &sum,
		const Accumulator &other_largest,
		double other_sum
	) noexcept;

	template <typename Accumulator>
	static double relative_exponential(
		const Accumulator &element,
		const Accumulator &reference
	) noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "logsumexp_kernel.inl"
