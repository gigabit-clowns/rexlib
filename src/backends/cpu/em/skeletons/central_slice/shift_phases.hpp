// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <rexlib/core/span.hpp>

#include <complex>
#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The phase factors of a run of in-plane shifts of a slice.
 *
 * The shift (x, y) multiplies the sample of the frequency (k_x, k_y) of a
 * half spectrum of extent n by exp(2 pi i (k_x x + k_y y) / n). That
 * factor is the product of one along x and one along y. A shift holds
 * n / 2 + 1 factors along x and n along y, as fill_axis_phase fills them,
 * with their real and imaginary parts apart.
 *
 * @tparam T The real type of the factors.
 */
template <typename T>
class shift_phases
{
public:
	/**
	 * @brief Construct the phases of an empty run.
	 *
	 * @param extent The extent n of the slice.
	 */
	explicit shift_phases(std::size_t extent);

	/**
	 * @brief Set the number of shifts of the run.
	 *
	 * The factors of the shifts are unspecified until they are set.
	 *
	 * @param count The number of shifts.
	 */
	void resize(std::size_t count);

	/**
	 * @brief Set a shift of the run.
	 *
	 * @param index The shift.
	 * @param x The shift along x, in samples.
	 * @param y The shift along y, in samples.
	 */
	void set_shift(std::size_t index, double x, double y) noexcept;

	/**
	 * @brief Get the number of shifts of the run.
	 *
	 * @return std::size_t The number of shifts.
	 */
	std::size_t get_count() const noexcept;

	/**
	 * @brief Get the real parts of the factors along x of a shift.
	 *
	 * @param index The shift.
	 * @return const T* The n / 2 + 1 real parts.
	 */
	const T* get_x_real(std::size_t index) const noexcept;

	/**
	 * @brief Get the imaginary parts of the factors along x of a shift.
	 *
	 * @param index The shift.
	 * @return const T* The n / 2 + 1 imaginary parts.
	 */
	const T* get_x_imaginary(std::size_t index) const noexcept;

	/**
	 * @brief Get the real parts of the factors along y of a shift.
	 *
	 * @param index The shift.
	 * @return const T* The n real parts.
	 */
	const T* get_y_real(std::size_t index) const noexcept;

	/**
	 * @brief Get the imaginary parts of the factors along y of a shift.
	 *
	 * @param index The shift.
	 * @return const T* The n imaginary parts.
	 */
	const T* get_y_imaginary(std::size_t index) const noexcept;

	/**
	 * @brief Sum the weighted factors of some shifts over a run of samples
	 * of a row.
	 *
	 * With w the weight of a shift and p its factor at a sample, the sum
	 * at a sample is that of w p over the shifts, added in their order.
	 * No shift gives 0.
	 *
	 * @param shifts The shifts.
	 * @param weights The weight of each of those shifts.
	 * @param row The row of the samples.
	 * @param first_column The column of the first sample.
	 * @param count The number of samples.
	 * @param real Receives the real part of the sum at each sample.
	 * @param imaginary Receives its imaginary part.
	 */
	void sum_factors(
		span<const std::size_t> shifts,
		span<const T> weights,
		std::size_t row,
		std::size_t first_column,
		std::size_t count,
		T *real,
		T *imaginary
	) const noexcept;

private:
	void fill(T *parts, std::size_t count, double shift) noexcept;

	sincos_run_function<double> m_sincos;
	std::size_t m_extent;
	std::size_t m_count;
	std::vector<std::complex<T>> m_factors;
	std::vector<T> m_x;
	std::vector<T> m_y;
};

} // namespace cpu
} // namespace rexlib

#include "shift_phases.inl"
