// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/constexpr.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The statistic of a matching whose transfer reads no input.
 *
 * It is another statistic over the inputs of that one but the input of the
 * transfer: the inputs after it are one place before.
 *
 * @tparam Statistic The other statistic, such as
 * slice_likelihood_statistic.
 *
 * @see unit_transfer
 */
template <typename Statistic>
class statistic_without_transfer
{
public:
	/**
	 * @brief What adds a slice matched against an image to the sums of a
	 * thread.
	 *
	 * @tparam T The real type of the operands.
	 */
	template <typename T>
	using tally_type = typename Statistic::template tally_type<T>;

	/**
	 * @brief Index of the marks of the hypotheses among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t mark_index =
		Statistic::mark_index -
		(Statistic::mark_index > Statistic::transfer_index ? 1 : 0);

	/**
	 * @brief Index of the images among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t image_index =
		Statistic::image_index -
		(Statistic::image_index > Statistic::transfer_index ? 1 : 0);

	/**
	 * @brief Index of the volumes among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t volume_index =
		Statistic::volume_index -
		(Statistic::volume_index > Statistic::transfer_index ? 1 : 0);

	/**
	 * @brief Index of the transforms among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t transform_index =
		Statistic::transform_index -
		(Statistic::transform_index > Statistic::transfer_index ? 1 : 0);

	/**
	 * @brief Index of the shifts among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t shift_index =
		Statistic::shift_index -
		(Statistic::shift_index > Statistic::transfer_index ? 1 : 0);

	/**
	 * @brief Index of the radial weights among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t radial_index =
		Statistic::radial_index -
		(Statistic::radial_index > Statistic::transfer_index ? 1 : 0);

	/**
	 * @brief Get the mark of a hypothesis to skip.
	 *
	 * @tparam T The real type of the marks.
	 * @return T That of the other statistic.
	 */
	template <typename T>
	static T get_skipping_mark() noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "statistic_without_transfer.inl"
