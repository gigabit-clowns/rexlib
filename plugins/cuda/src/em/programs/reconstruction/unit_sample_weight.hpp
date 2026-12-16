// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../skeletons/central_slice/slice_insertion_launchers.hpp"

#include <rexlib/backends/portable/annotations.hpp>
#include <rexlib/em/ops/reconstruction/insert_slices_operation.hpp>

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The weights of the samples of insert_slices on a device: 1 in the
 * numerator and in the denominator.
 *
 * The policy of an insertion names where its inputs are, what the host
 * derives from the operation for the kernels, and the weights a and b of a
 * sample of an image, which an image's state gives.
 */
struct unit_sample_weight
{
	/// The input of the transforms.
	static constexpr std::size_t transform_index = 3;
	/// The input of the shifts.
	static constexpr std::size_t shift_index = 4;
	/// The input of the weights of the shifts.
	static constexpr std::size_t weight_index = 5;
	/// The input of the radial weights.
	static constexpr std::size_t radial_index = 6;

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
		const em::insert_slices_operation& /*operation*/,
		std::size_t /*extent*/
	) noexcept
	{
		return parameters_type{ 0 };
	}

	/**
	 * @brief The weights of the samples of one image.
	 */
	template <typename T>
	struct image_state
	{
		/**
		 * @brief Read what the image's weights depend on.
		 *
		 * @param parameters The parameters of the operation.
		 * @param operands The operands of the insertion.
		 * @param offsets The offsets of the inputs at the image, in bytes.
		 */
		REXLIB_PORTABLE_FUNCTION
		image_state(
			const parameters_type& /*parameters*/,
			const slice_insertion_operands& /*operands*/,
			const std::int64_t* /*offsets*/
		) noexcept
		{
		}

		/**
		 * @brief Give the weights a and b of a sample.
		 */
		REXLIB_PORTABLE_FUNCTION
		void operator()(
			std::int32_t /*k_x*/,
			std::int32_t /*k_y*/,
			T &numerator_weight,
			T &denominator_weight
		) const noexcept
		{
			numerator_weight = T(1);
			denominator_weight = T(1);
		}
	};
};

} // namespace cuda
} // namespace rexlib
