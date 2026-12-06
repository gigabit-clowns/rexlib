// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/slice_shell_tally.hpp>

#include <rexlib/core/platform/constexpr.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The statistic of a matching that correlates its hypotheses shell
 * by shell.
 *
 * The inputs are the cross sums and the power sums to add to, the images,
 * the volumes, the transforms, the shifts, the input of the transfer, the
 * weights of the hypotheses and the radial weights. The mark of a
 * hypothesis is its weight: a hypothesis whose weight is 0 is skipped.
 * Every other hypothesis adds its weight times its cross sum and its
 * power sum to those of every shell.
 *
 * @see em::correlate_ctf_slices_operation
 */
class slice_shell_statistic
{
public:
	/**
	 * @brief What adds a slice correlated with an image to the sums of a
	 * thread.
	 *
	 * @tparam T The real type of the operands.
	 */
	template <typename T>
	using tally_type = slice_shell_tally<T>;

	/**
	 * @brief Index of the images among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t image_index = 2;

	/**
	 * @brief Index of the volumes among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t volume_index = 3;

	/**
	 * @brief Index of the transforms among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t transform_index = 4;

	/**
	 * @brief Index of the shifts among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t shift_index = 5;

	/**
	 * @brief Index of the input of the transfer among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t transfer_index = 6;

	/**
	 * @brief Index of the marks of the hypotheses among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t mark_index = 7;

	/**
	 * @brief Index of the radial weights among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t radial_index = 8;

	/**
	 * @brief Get the mark of a hypothesis to skip.
	 *
	 * @tparam T The real type of the marks.
	 * @return T Zero.
	 */
	template <typename T>
	static T get_skipping_mark() noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "slice_shell_statistic.inl"
