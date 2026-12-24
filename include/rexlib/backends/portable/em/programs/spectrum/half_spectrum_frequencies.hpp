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
 * @brief The columns of a row of a half spectrum whose frequencies fall in
 * one shell: [first, end), empty when first is not below end.
 */
struct half_spectrum_column_run
{
	/// The first column of the run.
	std::uint64_t first;

	/// One past the last column of the run.
	std::uint64_t end;
};

/**
 * @brief The frequencies of the half spectrum of a signal of N samples
 * along each axis, and their shells.
 *
 * A frequency is a signed index. An axis of N elements holds the
 * frequencies 0 to (N - 1) / 2 followed by the negative ones, as
 * numpy.fft.fftfreq times N. The last axis holds the N / 2 + 1 frequencies
 * from 0 on, as numpy.fft.rfftfreq times N, and each of its elements also
 * stands for the opposite frequency.
 *
 * The shell of a frequency is its magnitude rounded to the nearest integer,
 * @ref rounded_square_root of its squared magnitude. The shells 0 to N / 2
 * are kept; a frequency beyond them belongs to none.
 */
class half_spectrum_frequencies
{
public:
	/**
	 * @brief Construct the frequencies of a signal.
	 *
	 * @param extent The number of samples N along each axis. Positive.
	 */
	REXLIB_PORTABLE_FUNCTION
	explicit half_spectrum_frequencies(std::size_t extent) noexcept;

	/**
	 * @brief Get the number of samples along each axis.
	 *
	 * @return std::size_t The extent N.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::size_t get_extent() const noexcept;

	/**
	 * @brief Get the number of frequency shells.
	 *
	 * @return std::size_t N / 2 + 1, rounded down: the shells 0 to N / 2,
	 * which is also the number of elements of the last axis.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::size_t get_shell_count() const noexcept;

	/**
	 * @brief Square the frequency of an element of an axis of N elements.
	 *
	 * @param index The index of the element. Less than N.
	 * @return std::uint64_t The square of its signed frequency.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint64_t square_frequency(std::size_t index) const noexcept;

	/**
	 * @brief Get the number of frequencies an element of the last axis
	 * stands for.
	 *
	 * It is also the number of elements of any other axis whose frequency
	 * has the magnitude @p column.
	 *
	 * @param column The index of the element along the last axis. At most
	 * N / 2.
	 * @return std::uint64_t 1 for the frequency 0 and, with an even N, for
	 * N / 2, which are their own opposites. 2 for any other.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint64_t get_multiplicity(std::size_t column) const noexcept;

	/**
	 * @brief Get the columns of a row whose frequencies fall in a shell.
	 *
	 * Along a row the shell never decreases and grows by one at most from a
	 * column to the next, so the columns of a shell are one run, and the
	 * shells of a row are every shell from that of its column 0 to that of
	 * its last.
	 *
	 * @param shell The shell. Less than @ref get_shell_count.
	 * @param leading_squared_radius The sum of the squared frequencies of
	 * the row along every axis but the last.
	 * @return half_spectrum_column_run The columns c with
	 * rounded_square_root(leading_squared_radius + c c) == shell, within
	 * the last axis.
	 */
	REXLIB_PORTABLE_FUNCTION
	half_spectrum_column_run get_shell_columns(
		std::uint64_t shell,
		std::uint64_t leading_squared_radius
	) const noexcept;

	/**
	 * @brief Count the frequencies a run of columns of a row stands for.
	 *
	 * @param run The columns, within the last axis.
	 * @return std::uint64_t The sum of @ref get_multiplicity over the
	 * columns, 0 for an empty run.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint64_t count_frequencies(
		const half_spectrum_column_run &run
	) const noexcept;

private:
	std::size_t m_extent;
};

/**
 * @brief How the rows of a half spectrum, the runs along its last axis,
 * are cut into slabs of consecutive rows.
 *
 * About as many slabs as rows in a slab, a plane of a cubic volume. A
 * radial average sums each slab on its own, shell by shell, and adds the
 * sums of the slabs in order, so the cut fixes the order of the additions
 * on every backend.
 */
class half_spectrum_slabs
{
public:
	/**
	 * @brief Cut the rows.
	 *
	 * @param row_count The number of rows. Positive.
	 */
	REXLIB_PORTABLE_FUNCTION
	explicit half_spectrum_slabs(std::uint64_t row_count) noexcept;

	/**
	 * @brief Get the number of rows of a slab, the last one aside.
	 *
	 * @return std::uint64_t The square root of the number of rows, rounded
	 * to the nearest integer, at least one.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint64_t get_rows_per_slab() const noexcept;

	/**
	 * @brief Get the number of slabs.
	 *
	 * @return std::uint64_t The slabs, the last one holding what remains.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint64_t get_slab_count() const noexcept;

	/**
	 * @brief Get the first row of a slab.
	 *
	 * @param slab The slab. Less than @ref get_slab_count.
	 * @return std::uint64_t Its first row.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint64_t get_first_row(std::uint64_t slab) const noexcept;

	/**
	 * @brief Get one past the last row of a slab.
	 *
	 * @param slab The slab. Less than @ref get_slab_count.
	 * @return std::uint64_t One past its last row.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint64_t get_end_row(std::uint64_t slab) const noexcept;

private:
	std::uint64_t m_row_count;
	std::uint64_t m_rows_per_slab;
};

} // namespace portable
} // namespace rexlib

#include "half_spectrum_frequencies.inl"
