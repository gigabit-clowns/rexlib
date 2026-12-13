// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "fourier_transform_kind.hpp"

#include <rexlib/ops/fourier/fourier_normalization.hpp>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The inverse transform of a half spectrum into a real signal, for
 * @ref fourier_program_builder.
 *
 * The input holds `n / 2 + 1` elements along the last axis named, where
 * the output holds `n`.
 *
 * @tparam Fft The Fourier transform algorithm, as
 * @ref complex_fourier_transform describes it, whose geometry is of
 * fourier_transform_kind::complex_to_real.
 */
template <typename Fft>
struct complex_to_real_fourier_transform
{
	/// The Fourier transform algorithm.
	using fft_type = Fft;

	/**
	 * @brief Get which way round the transform goes.
	 *
	 * @return ops::fourier_direction Always
	 * ops::fourier_direction::inverse.
	 */
	static constexpr ops::fourier_direction get_direction() noexcept
	{
		return ops::fourier_direction::inverse;
	}

	/**
	 * @brief Get the domain of each operand.
	 *
	 * @return fourier_transform_kind Always
	 * fourier_transform_kind::complex_to_real.
	 */
	static constexpr fourier_transform_kind get_kind() noexcept
	{
		return fourier_transform_kind::complex_to_real;
	}
};

} // namespace cuda
} // namespace rexlib
