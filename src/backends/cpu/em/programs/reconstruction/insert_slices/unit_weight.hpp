// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/constexpr.hpp>
#include <rexlib/em/ops/reconstruction/insert_slices_operation.hpp>

#include <cstddef>
#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The sample weights of insert_slices: 1 for the numerator and 1
 * for the denominator.
 *
 * @see slice_insertion_functor
 * @see em::insert_slices_operation
 */
class unit_weight
{
public:
	/**
	 * @brief Parameters of the operation. None.
	 */
	class parameters_type
	{
	};

	/**
	 * @brief The state of one slice. None.
	 *
	 * @tparam T The real type of the weights.
	 */
	template <typename T>
	class slice_state
	{
	public:
		slice_state() noexcept = default;

		/**
		 * @brief Build the state of a slice.
		 *
		 * @param parameters The parameters of the operation.
		 */
		explicit slice_state(const parameters_type &parameters) noexcept;
	};

	/**
	 * @brief Index of the transforms among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t transform_index = 3;

	/**
	 * @brief Index of the shifts among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t shift_index = 4;

	/**
	 * @brief Index of the weights of the slices among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t weight_index = 5;

	/**
	 * @brief Index of the radial weights among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t radial_index = 6;

	/**
	 * @brief Indices of the inputs the state of a slice reads. None.
	 */
	using state_input_indices_type = std::index_sequence<>;

	/**
	 * @brief Get the parameters of an operation.
	 *
	 * @param operation The operation.
	 * @param extent The extent of a slice.
	 * @return parameters_type The parameters.
	 */
	static parameters_type make_parameters(
		const em::insert_slices_operation &operation,
		std::size_t extent
	) noexcept;

	/**
	 * @brief Fill the weights of a run of samples of one row of a slice.
	 *
	 * @tparam T The real type of the weights.
	 * @param state The state of the slice.
	 * @param stored_row The stored index of the row.
	 * @param k_y The frequency of the row along y.
	 * @param k_begin The first sample.
	 * @param count The number of samples.
	 * @param numerator_weights Receives the weight of each sample in the
	 * numerator.
	 * @param denominator_weights Receives the weight of each sample in the
	 * denominator.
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

#include "unit_weight.inl"
