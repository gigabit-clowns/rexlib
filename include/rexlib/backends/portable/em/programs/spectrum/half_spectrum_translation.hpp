// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../annotations.hpp"

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace portable
{

/**
 * @brief The phase factors that translate the half spectrum of a square
 * image.
 *
 * The factor of the frequency k = (k_x, k_y) is exp(-2 pi i t), where t is
 * the phase in turns, (k_x s_x + k_y s_y) / n, less the nearest whole
 * number. The construction divides each r = -s / n in double precision,
 * with what the division rounds away recovered exactly by a fused
 * multiply-add, reduces it to [-1/2, 1/2] and splits it into r_hi + r_lo,
 * r_hi a multiple of 2^-p with p chosen so that k r_hi is exact in T for
 * every |k| <= n / 2. A factor
 * then computes in T alone: k r_hi less its nearest whole number is exact,
 * k r_lo is rounded once and is below 2^-p n / 2 in modulus, and only the
 * sum of the two axes and the cosine and sine of 2 pi t round further. A
 * shift of any size therefore costs no accuracy, which a phase 2 pi k s / n
 * computed before its reduction would.
 *
 * It computes one factor. How a run of them is computed is each backend's
 * own: the CPU tabulates the factors of each axis in double precision, a
 * device computes each element's in T.
 *
 * @tparam Complex The complex type the factors are computed in, built from
 * its two parts.
 *
 * @see em::translate_half_spectrum_2d_operation
 */
template <typename Complex>
class half_spectrum_translation
{
public:
	/// The real type the factors are computed in.
	using value_type = typename Complex::value_type;

	/**
	 * @brief Construct the translation by no shift, whose factors are 1.
	 */
	REXLIB_PORTABLE_FUNCTION
	half_spectrum_translation() noexcept;

	/**
	 * @brief Construct the translation of an image.
	 *
	 * @param extent The number of pixels n along each axis of the image.
	 * Positive.
	 * @param shift_x The translation s_x along x, in pixels. Finite.
	 * @param shift_y The translation s_y along y, in pixels. Finite.
	 */
	REXLIB_PORTABLE_FUNCTION
	half_spectrum_translation(
		std::size_t extent,
		double shift_x,
		double shift_y
	) noexcept;

	/**
	 * @brief Compute the factor of a frequency.
	 *
	 * @param k_x The frequency along x, in [-n / 2, n / 2].
	 * @param k_y The frequency along y, in [-n / 2, n / 2].
	 * @return Complex exp(-2 pi i (k_x s_x + k_y s_y) / n).
	 */
	REXLIB_PORTABLE_FUNCTION
	Complex operator()(std::int32_t k_x, std::int32_t k_y) const noexcept;

	/**
	 * @brief Compute the phase of a frequency, in turns.
	 *
	 * @param k_x The frequency along x, in [-n / 2, n / 2].
	 * @param k_y The frequency along y, in [-n / 2, n / 2].
	 * @return value_type -(k_x s_x + k_y s_y) / n less its nearest whole
	 * number, in [-1/2, 1/2].
	 */
	REXLIB_PORTABLE_FUNCTION
	value_type compute_turns(
		std::int32_t k_x,
		std::int32_t k_y
	) const noexcept;

	/**
	 * @brief Get the exponent p of the split of the shifts of an extent.
	 *
	 * @param extent The number of pixels n along each axis. Positive.
	 * @return int The greatest p for which k m 2^-p is exact in T for
	 * every whole |k| <= n / 2 and |m| <= 2^(p - 1).
	 */
	REXLIB_PORTABLE_FUNCTION
	static int get_split_exponent(std::size_t extent) noexcept;

private:
	REXLIB_PORTABLE_FUNCTION
	static value_type compute_axis_turns(
		std::int32_t k,
		value_type high,
		value_type low
	) noexcept;

	value_type m_high_x;
	value_type m_low_x;
	value_type m_high_y;
	value_type m_low_y;
};

} // namespace portable
} // namespace rexlib

#include "half_spectrum_translation.inl"
