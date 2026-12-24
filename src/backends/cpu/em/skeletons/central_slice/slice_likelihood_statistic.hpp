// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/slice_likelihood_tally.hpp>

#include <rexlib/core/platform/constexpr.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The statistic of a matching that scores its hypotheses.
 *
 * The inputs are the scores to add to, the images, the volumes, the
 * transforms, the shifts, the input of the transfer and the radial
 * weights. The mark of a hypothesis is its score to add to: a hypothesis
 * whose score is minus infinity is skipped. Every other hypothesis adds
 * 2 cross - power to its score.
 *
 * @see em::match_ctf_slices_likelihood_operation
 */
class slice_likelihood_statistic
{
public:
	/**
	 * @brief What adds a slice matched against an image to the sums of a
	 * thread.
	 *
	 * @tparam T The real type of the operands.
	 */
	template <typename T>
	using tally_type = slice_likelihood_tally<T>;

	/**
	 * @brief Index of the marks of the hypotheses among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t mark_index = 0;

	/**
	 * @brief Index of the images among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t image_index = 1;

	/**
	 * @brief Index of the volumes among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t volume_index = 2;

	/**
	 * @brief Index of the transforms among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t transform_index = 3;

	/**
	 * @brief Index of the shifts among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t shift_index = 4;

	/**
	 * @brief Index of the input of the transfer among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t transfer_index = 5;

	/**
	 * @brief Index of the radial weights among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t radial_index = 6;

	/**
	 * @brief Get the mark of a hypothesis to skip.
	 *
	 * @tparam T The real type of the marks.
	 * @return T Minus infinity.
	 */
	template <typename T>
	static T get_skipping_mark() noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "slice_likelihood_statistic.inl"
