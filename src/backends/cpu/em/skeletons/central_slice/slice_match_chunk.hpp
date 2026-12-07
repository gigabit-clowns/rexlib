// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/constexpr.hpp>

#include <array>
#include <complex>
#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Weighs a run of samples of a slice against those of an image.
 *
 * With S a sample of the slice, X that of the image, c its transfer and w
 * its match weight, a chunk holds two values per sample. The product is
 * w c conj(S) X, with its real and imaginary parts apart. The power is
 * w c^2 |S|^2.
 *
 * Meant to live on the stack of the function that weighs: no pointer it
 * is handed can reach an object there, which lets the loop filling the
 * chunk vectorize without checking for overlap.
 *
 * @tparam T The real type of the operands.
 */
template <typename T>
class slice_match_chunk
{
public:
	using complex_type = std::complex<T>;

	/**
	 * @brief Number of samples a chunk holds.
	 *
	 * The value is a guess. It is not tuned to any machine.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t size = 64;

	using value_array_type = std::array<T, size>;

	/**
	 * @brief Weigh a run of samples.
	 *
	 * The values of the chunk past the run are unspecified.
	 *
	 * @param slice The samples of the slice.
	 * @param image The samples of the image.
	 * @param transfer The transfer of the image at the samples.
	 * @param weights The match weights of the image at the samples.
	 * @param count The number of samples, at most the size of a chunk.
	 */
	void weigh(
		const complex_type *slice,
		const complex_type *image,
		const T *transfer,
		const T *weights,
		std::size_t count
	) noexcept;

	/**
	 * @brief Get the real parts of the products.
	 *
	 * @return const value_array_type& The real part per sample.
	 */
	const value_array_type& get_real() const noexcept;

	/**
	 * @brief Get the imaginary parts of the products.
	 *
	 * @return const value_array_type& The imaginary part per sample.
	 */
	const value_array_type& get_imaginary() const noexcept;

	/**
	 * @brief Get the powers.
	 *
	 * @return const value_array_type& The power per sample.
	 */
	const value_array_type& get_powers() const noexcept;

private:
	value_array_type m_real;
	value_array_type m_imaginary;
	value_array_type m_powers;
};

} // namespace cpu
} // namespace rexlib

#include "slice_match_chunk.inl"
