// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <complex>
#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The sum of the slices that share a transform.
 *
 * A summed slice holds a numerator image, n rows of n / 2 + 1 complex
 * samples, and a denominator image of as many real samples, both
 * contiguous. It also holds a mark per shell: 1 for a shell it has samples
 * in, and 0 for the others.
 *
 * @tparam T The real type of the samples.
 */
template <typename T>
class summed_slice
{
public:
	using complex_type = std::complex<T>;

	/**
	 * @brief Construct an empty sum.
	 *
	 * @param extent The extent n of a slice.
	 */
	explicit summed_slice(std::size_t extent);

	/**
	 * @brief Empty the sum.
	 */
	void clear() noexcept;

	/**
	 * @brief Mark the shells whose radial weight is not 0.
	 *
	 * @param radial The weight of each of the n / 2 + 1 shells.
	 * @param radial_stride The stride between the weights.
	 */
	void add_shells(const T *radial, std::ptrdiff_t radial_stride) noexcept;

	/**
	 * @brief Get the extent of a slice.
	 *
	 * @return std::size_t The extent n.
	 */
	std::size_t get_extent() const noexcept;

	/**
	 * @brief Get the numerator image.
	 *
	 * @return complex_type* The n rows of n / 2 + 1 samples.
	 */
	complex_type* get_numerator() noexcept;

	/**
	 * @brief Get the numerator image.
	 *
	 * @return const complex_type* The n rows of n / 2 + 1 samples.
	 */
	const complex_type* get_numerator() const noexcept;

	/**
	 * @brief Get the denominator image.
	 *
	 * @return T* The n rows of n / 2 + 1 samples.
	 */
	T* get_denominator() noexcept;

	/**
	 * @brief Get the denominator image.
	 *
	 * @return const T* The n rows of n / 2 + 1 samples.
	 */
	const T* get_denominator() const noexcept;

	/**
	 * @brief Get the marks of the shells.
	 *
	 * @return const T* The mark of each of the n / 2 + 1 shells.
	 */
	const T* get_shells() const noexcept;

	/**
	 * @brief Get the last marked shell.
	 *
	 * @return std::ptrdiff_t The shell, or -1 when none is marked.
	 */
	std::ptrdiff_t get_last_shell() const noexcept;

private:
	std::size_t m_extent;
	std::vector<complex_type> m_numerator;
	std::vector<T> m_denominator;
	std::vector<T> m_shells;
	std::ptrdiff_t m_last_shell;
};

} // namespace cpu
} // namespace rexlib

#include "summed_slice.inl"
