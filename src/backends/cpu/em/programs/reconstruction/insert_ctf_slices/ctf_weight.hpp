// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <core/layout/operand_core.hpp>

#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_2d.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/platform/constexpr.hpp>
#include <rexlib/em/ops/reconstruction/insert_ctf_slices_operation.hpp>

#include <cstddef>
#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The sample weights of insert_ctf_slices: the CTF c(k) for the
 * numerator and c(k)^2 for the denominator.
 *
 * @see slice_insertion_functor
 * @see em::insert_ctf_slices_operation
 */
class ctf_weight
{
public:
	/**
	 * @brief Parameters of the operation: the coefficients of the phase.
	 */
	using parameters_type = portable::ctf_phase_coefficients;

	/**
	 * @brief The CTF of one slice.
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
		 * @param ctf The four CTF parameters of the slice.
		 * @param ctf_core The core of the CTF parameters.
		 */
		slice_state(
			const parameters_type &parameters,
			const T *ctf,
			const operand_core &ctf_core
		) noexcept;

		/**
		 * @brief Get the CTF of the slice.
		 *
		 * @return const portable::contrast_transfer_function_2d<T>& The CTF.
		 */
		const portable::contrast_transfer_function_2d<T>&
		get_function() const noexcept;

		/**
		 * @brief Get what evaluates the sine of the phase.
		 *
		 * @return unary_run_function<T> The sine over a run.
		 */
		unary_run_function<T> get_sine() const noexcept;

	private:
		unary_run_function<T> m_sine = nullptr;
		portable::contrast_transfer_function_2d<T> m_function;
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
	static REXLIB_CONST_CONSTEXPR std::size_t weight_index = 6;

	/**
	 * @brief Index of the radial weights among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t radial_index = 7;

	/**
	 * @brief Indices of the inputs the state of a slice reads: the CTF
	 * parameters.
	 */
	using state_input_indices_type = std::index_sequence<5>;

	/**
	 * @brief Get the parameters of an operation.
	 *
	 * @param operation The operation.
	 * @param extent The extent of a slice.
	 * @return parameters_type The parameters.
	 */
	static parameters_type make_parameters(
		const em::insert_ctf_slices_operation &operation,
		std::size_t extent
	) noexcept;

	/**
	 * @brief Fill the weights of a run of samples of one row of a slice.
	 *
	 * The CTF is even, so a sample and its Hermitian partner share it.
	 *
	 * @tparam T The real type of the weights.
	 * @param state The state of the slice.
	 * @param stored_row The stored index of the row.
	 * @param k_y The frequency of the row along y.
	 * @param k_begin The first sample.
	 * @param count The number of samples.
	 * @param numerator_weights Receives c(k) for each sample.
	 * @param denominator_weights Receives c(k)^2 for each sample.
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

#include "ctf_weight.inl"
