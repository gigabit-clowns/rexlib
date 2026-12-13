// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "fourier_transform_kind.hpp"

#include <rexlib/ops/fourier/fourier_normalization.hpp>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The forward transform of a real signal into its half spectrum, for
 * @ref fourier_program_builder.
 *
 * The output holds `n / 2 + 1` elements along the last axis named, where
 * the input holds `n`.
 *
 * @tparam Fft The Fourier transform algorithm, as
 * @ref complex_fourier_transform describes it, whose geometry is of
 * fourier_transform_kind::real_to_complex.
 */
template <typename Fft>
struct real_to_complex_fourier_transform
{
	/// The Fourier transform algorithm.
	using fft_type = Fft;

	/**
	 * @brief Get which way round the transform goes.
	 *
	 * @return ops::fourier_direction Always
	 * ops::fourier_direction::forward.
	 */
	static constexpr ops::fourier_direction get_direction() noexcept
	{
		return ops::fourier_direction::forward;
	}

	/**
	 * @brief Get the domain of each operand.
	 *
	 * @return fourier_transform_kind Always
	 * fourier_transform_kind::real_to_complex.
	 */
	static constexpr fourier_transform_kind get_kind() noexcept
	{
		return fourier_transform_kind::real_to_complex;
	}
};

} // namespace cuda
} // namespace rexlib
