// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "fourier_transform_kind.hpp"

#include <rexlib/ops/fourier/fourier_normalization.hpp>

namespace rexlib
{
namespace cuda
{

/**
 * @brief A transform between two complex operands of the same extents, for
 * @ref fourier_program_builder.
 *
 * Serves the forward transform, which also takes a real operand, and its
 * inverse, which differ in the direction alone.
 *
 * @tparam Fft The Fourier transform algorithm, such as @ref cufft_fft. It is
 * constructed from a @ref fourier_transform_geometry, the complex element
 * type, the ordinal of the device and the program cache, gives the size of
 * its work area through `get_work_size()`, and issues a batch through
 * `transform(direction, output, input, work_area, stream)`. Its `supports`
 * predicate says which element types the builder accepts.
 * @tparam Direction Which way round to transform.
 */
template <typename Fft, ops::fourier_direction Direction>
struct complex_fourier_transform
{
	/// The Fourier transform algorithm.
	using fft_type = Fft;

	/**
	 * @brief Get which way round the transform goes.
	 *
	 * @return ops::fourier_direction The direction.
	 */
	static constexpr ops::fourier_direction get_direction() noexcept
	{
		return Direction;
	}

	/**
	 * @brief Get the domain of each operand.
	 *
	 * @return fourier_transform_kind Always
	 * fourier_transform_kind::complex_to_complex.
	 */
	static constexpr fourier_transform_kind get_kind() noexcept
	{
		return fourier_transform_kind::complex_to_complex;
	}
};

/**
 * @brief The forward transform of a complex or real signal.
 *
 * @tparam Fft The Fourier transform algorithm.
 */
template <typename Fft>
using forward_complex_fourier_transform =
	complex_fourier_transform<Fft, ops::fourier_direction::forward>;

/**
 * @brief The inverse transform of a complex spectrum.
 *
 * @tparam Fft The Fourier transform algorithm.
 */
template <typename Fft>
using inverse_complex_fourier_transform =
	complex_fourier_transform<Fft, ops::fourier_direction::inverse>;

} // namespace cuda
} // namespace rexlib
