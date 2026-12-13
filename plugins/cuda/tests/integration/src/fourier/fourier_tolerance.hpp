// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/fourier/fourier_normalization.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/// The error of one side, in unit roundoffs per level of a transform.
constexpr double fourier_level_error = 24.0;

/// The levels a real transform adds along the halved axis to a complex one.
constexpr double fourier_real_levels = 1.0;

/**
 * @brief Get the greatest distance two complex transforms of the same line
 * may be apart, in each part of each element.
 *
 * A computed radix-2 transform of `n` points is within
 * `log2(n)·η / (1 − log2(n)·η)` of the exact one, relative to its Euclidean
 * norm, where `η = μ + γ(4)·(√2 + μ)` and `μ` is the error of the twiddle
 * factors (Higham, Accuracy and Stability of Numerical Algorithms, 2nd
 * ed., theorem 24.2): about `(1 + 4√2)·u` per level with twiddles correct
 * to the unit roundoff `u`. A size with large prime factors runs
 * Bluestein's algorithm, three transforms of a size below `4·n` and two
 * products by a chirp, so a level of `log2(n) + 2` costs at most three
 * such errors and the chirps a few more: @ref fourier_level_error, 24, per
 * level covers it, and the fraction of it the tests use is reported in the
 * pull request. Neither pocketfft nor cuFFT documents its error, so the
 * constant is this derivation and not a promise of either library.
 *
 * A transform along several axes applies one along each in turn, and the
 * transform along an axis of `n` points multiplies the Euclidean norm by
 * exactly `√n`: their relative errors add, `L = Σ (⌈log2 n⌉ + 2)` over the
 * axes of more than one point. The output's norm is `√N·‖x‖₂` for `N`
 * points in all, and the scale multiplies it, rounding once more. An
 * element is no further off than the norm of the whole error, so each side
 * is within `(c·L + 1)·u·√N·‖x‖₂·scale`, and two sides within twice that.
 * The type's smallest subnormal is added, so that a line of zeros, whose
 * zeros either side may sign, agrees.
 *
 * @param type The element type of the output, a complex type.
 * @param extents The extents of the transformed axes.
 * @param square_sum The square of the Euclidean norm of the line of the
 * input, all parts.
 * @param scale The factor the transform multiplies its result by.
 * @return double The distance.
 * @throws std::invalid_argument If @p type is not complex.
 */
double measure_fourier_distance(
	numerical_type type,
	span<const std::size_t> extents,
	double square_sum,
	double scale
);

/**
 * @brief Make the tolerance of a complex transform along some axes.
 *
 * @param type The element type of the output, a complex type.
 * @param axes The transformed axes, each below the rank of the input.
 * @param normalization Which of the transform pair carries the scaling.
 * @param direction Which way round the transform goes.
 * @return tolerance The distance of each element, as
 * @ref measure_fourier_distance gives it from the line of the input the
 * element is a transform of.
 * @throws std::invalid_argument If @p type is not complex.
 */
tolerance make_fourier_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes,
	ops::fourier_normalization normalization,
	ops::fourier_direction direction
);

/**
 * @brief Get the greatest distance two real transforms of the same line may
 * be apart, in each part of each element.
 *
 * As @ref measure_fourier_distance, with @ref fourier_real_levels more:
 * a real transform of `n` points runs a complex one of `n / 2` points,
 * `log2(n) − 1` levels, and a pass that splits or joins its halves with
 * one product by a twiddle factor and one sum, no more than two levels.
 *
 * @param type The element type of the spectrum, a complex type.
 * @param extents The extents of the signal along the transformed axes.
 * @param square_sum The square of the Euclidean norm of the whole line of
 * the input, all parts.
 * @param scale The factor the transform multiplies its result by.
 * @return double The distance.
 * @throws std::invalid_argument If @p type is not complex.
 */
double measure_real_fourier_distance(
	numerical_type type,
	span<const std::size_t> extents,
	double square_sum,
	double scale
);

/**
 * @brief Make the tolerance of a transform between a real signal and its
 * half spectrum along some axes.
 *
 * The distance of each element is that @ref measure_real_fourier_distance
 * gives from the line of the input the element is a transform of. A signal
 * gives the norm of its line. A half spectrum gives `√2` times the norm of
 * its line: the spectrum of a real signal holds the conjugate of each
 * coefficient it stores, but the first and, for an even signal, the last,
 * so the whole line's norm is at most that.
 *
 * @param type The element type of the spectrum, a complex type.
 * @param axes The transformed axes, each below the rank of the input. The
 * last is halved.
 * @param extent The number of samples of the signal along the last axis.
 * @param normalization Which of the transform pair carries the scaling.
 * @param direction Forward from the signal to its half spectrum, inverse
 * from the half spectrum to the signal.
 * @return tolerance The distance of each element.
 * @throws std::invalid_argument If @p type is not complex, or if @p axes
 * is empty.
 */
tolerance make_real_fourier_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes,
	std::size_t extent,
	ops::fourier_normalization normalization,
	ops::fourier_direction direction
);

} // namespace cuda
} // namespace rexlib
