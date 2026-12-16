// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../skeletons/central_slice/slice_insertion_launchers.hpp"

#include <rexlib/backends/portable/annotations.hpp>
#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_2d.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/parameters/ctf_optics/ctf_phase_coefficients.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/reconstruction/insert_ctf_slices_operation.hpp>
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The weights of the samples of insert_ctf_slices on a device: the
 * CTF c(k) of the image in the numerator and c(k)^2 in the denominator.
 *
 * c is the portable point form, from the coefficients the host derives as
 * the CPU's ctf_weight derives them. It is even, so a sample and its
 * Hermitian partner share it.
 *
 * @see unit_sample_weight
 */
struct ctf_sample_weight
{
	/// The input of the transforms.
	static constexpr std::size_t transform_index = 3;
	/// The input of the shifts.
	static constexpr std::size_t shift_index = 4;
	/// The input of the CTF parameters.
	static constexpr std::size_t ctf_index = 5;
	/// The input of the weights of the shifts.
	static constexpr std::size_t weight_index = 6;
	/// The input of the radial weights.
	static constexpr std::size_t radial_index = 7;

	/// What the host derives from the operation: the coefficients of the
	/// phase.
	using parameters_type = portable::ctf_phase_coefficients;

	/**
	 * @brief Derive the parameters of an operation.
	 *
	 * @param operation The operation.
	 * @param extent The extent n of a slice.
	 */
	static parameters_type make_parameters(
		const em::insert_ctf_slices_operation &operation,
		std::size_t extent
	)
	{
		return em::make_ctf_phase_coefficients(
			operation.get_optics(),
			operation.get_pixel_size(),
			extent
		);
	}

	/**
	 * @brief The CTF of one image.
	 */
	template <typename T>
	class image_state
	{
	public:
		/**
		 * @brief Build the CTF of the image from its four parameters.
		 *
		 * @param parameters The parameters of the operation.
		 * @param operands The operands of the insertion.
		 * @param offsets The offsets of the inputs at the image, in bytes.
		 */
		REXLIB_PORTABLE_FUNCTION
		image_state(
			const parameters_type &parameters,
			const slice_insertion_operands &operands,
			const std::int64_t *offsets
		) noexcept
			: m_function(
				parameters,
				read(operands, offsets, 0),
				read(operands, offsets, 1),
				read(operands, offsets, 2),
				read(operands, offsets, 3)
			)
		{
		}

		/**
		 * @brief Give the weights a and b of a sample.
		 */
		REXLIB_PORTABLE_FUNCTION
		void operator()(
			std::int32_t k_x,
			std::int32_t k_y,
			T &numerator_weight,
			T &denominator_weight
		) const noexcept
		{
			const T value =
				m_function(static_cast<T>(k_x), static_cast<T>(k_y));
			numerator_weight = value;
			denominator_weight = value * value;
		}

	private:
		/// The CTF of the image.
		portable::contrast_transfer_function_2d<T> m_function;

		/// Read one of the image's CTF parameters.
		REXLIB_PORTABLE_FUNCTION
		static double read(
			const slice_insertion_operands &operands,
			const std::int64_t *offsets,
			std::int64_t index
		) noexcept
		{
			return static_cast<double>(*reinterpret_cast<const T*>(
				operands.inputs[ctf_index] + offsets[ctf_index] +
				index * operands.input_cores[ctf_index].get_stride(0)
			));
		}
	};
};

} // namespace cuda
} // namespace rexlib
