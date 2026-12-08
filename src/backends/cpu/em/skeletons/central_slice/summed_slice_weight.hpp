// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "summed_slice.hpp"

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The sample weights of a summed slice: 1 for the numerator and the
 * sample of its denominator image for the denominator.
 *
 * It is the part of a sample weight policy a kernel reads to insert a
 * slice.
 *
 * @see slice_insertion_functor
 * @see summed_slice
 */
class summed_slice_weight
{
public:
	/**
	 * @brief The weights of one summed slice.
	 *
	 * @tparam T The real type of the weights.
	 */
	template <typename T>
	class slice_state
	{
	public:
		slice_state() noexcept;

		/**
		 * @brief Build the state of a summed slice.
		 *
		 * The denominator image of the summed slice is read for as long
		 * as the state is used.
		 *
		 * @param sum The summed slice.
		 */
		explicit slice_state(const summed_slice<T> &sum) noexcept;

		/**
		 * @brief Get the weight of a stored element.
		 *
		 * @param stored_row The stored index of the row.
		 * @param column The stored index of the column.
		 * @return T The sample of the denominator image.
		 */
		T get_weight(
			std::ptrdiff_t stored_row,
			std::ptrdiff_t column
		) const noexcept;

	private:
		const T *m_denominator;
		std::ptrdiff_t m_row_stride;
	};

	/**
	 * @brief Fill the weights of a run of samples of one row of a slice.
	 *
	 * The sample k of a row stands for a stored element and, through its
	 * sign, for its Hermitian partner; both have the weight of the stored
	 * element.
	 *
	 * @tparam T The real type of the weights.
	 * @param state The state of the slice.
	 * @param stored_row The stored index of the row.
	 * @param k_y The frequency of the row along y.
	 * @param k_begin The first sample.
	 * @param count The number of samples.
	 * @param numerator_weights Receives 1 for each sample.
	 * @param denominator_weights Receives the weight of each sample.
	 */
	template <typename T>
	static void fill(
		const slice_state<T> &state,
		std::ptrdiff_t stored_row,
		double k_y,
		std::ptrdiff_t k_begin,
		std::size_t count,
		T *numerator_weights,
		T *denominator_weights
	) noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "summed_slice_weight.inl"
