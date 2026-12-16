// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../skeletons/central_slice/slice_insertion_launchers.hpp"

#include <rexlib/backends/portable/annotations.hpp>
#include <rexlib/em/ops/reconstruction/insert_weighted_slices_operation.hpp>

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The weights of the samples of insert_weighted_slices on a device:
 * 1 in the numerator and the weight W(k) of the frequency in the
 * denominator.
 *
 * W is read at the stored element of the sample, which a sample and its
 * Hermitian partner share, as the CPU's spectrum_weight reads it.
 *
 * @see unit_sample_weight
 */
struct spectrum_sample_weight
{
	/// The input of the weights of the frequencies.
	static constexpr std::size_t spectrum_index = 3;
	/// The input of the transforms.
	static constexpr std::size_t transform_index = 4;
	/// The input of the shifts.
	static constexpr std::size_t shift_index = 5;
	/// The input of the weights of the shifts.
	static constexpr std::size_t weight_index = 6;
	/// The input of the radial weights.
	static constexpr std::size_t radial_index = 7;

	/// What the host derives from the operation: nothing.
	struct parameters_type
	{
		/// Unused.
		std::int32_t unused;
	};

	/**
	 * @brief Derive the parameters of an operation.
	 */
	static parameters_type make_parameters(
		const em::insert_weighted_slices_operation& /*operation*/,
		std::size_t /*extent*/
	) noexcept
	{
		return parameters_type{ 0 };
	}

	/**
	 * @brief The weights of the samples of one image.
	 */
	template <typename T>
	class image_state
	{
	public:
		/**
		 * @brief Read where the image's weights are.
		 *
		 * @param parameters The parameters of the operation.
		 * @param operands The operands of the insertion.
		 * @param offsets The offsets of the inputs at the image, in bytes.
		 */
		REXLIB_PORTABLE_FUNCTION
		image_state(
			const parameters_type& /*parameters*/,
			const slice_insertion_operands &operands,
			const std::int64_t *offsets
		) noexcept
			: m_weights(
				operands.inputs[spectrum_index] + offsets[spectrum_index]
			)
			, m_row_stride(operands.input_cores[spectrum_index].get_stride(0))
			, m_column_stride(
				operands.input_cores[spectrum_index].get_stride(1)
			)
			, m_extent(operands.slice_extent)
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
			const auto row = k_y < 0 ? k_y + m_extent : k_y;
			numerator_weight = T(1);
			denominator_weight = *reinterpret_cast<const T*>(
				m_weights + row * m_row_stride + k_x * m_column_stride
			);
		}

	private:
		/// The weights of the image, at the frequency 0.
		const char *m_weights;
		/// The strides of the rows and the columns, in bytes.
		std::int64_t m_row_stride;
		std::int64_t m_column_stride;
		/// The extent n of a slice.
		std::int32_t m_extent;
	};
};

} // namespace cuda
} // namespace rexlib
