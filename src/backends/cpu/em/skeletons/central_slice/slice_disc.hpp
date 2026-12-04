// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The samples of the half spectrum of a slice up to a last shell.
 *
 * A slice of extent n has n rows of n / 2 + 1 columns. The disc holds the
 * samples whose shell, |k| rounded to the nearest integer with halves up,
 * does not exceed the last one. It leaves out the row and the column of
 * the Nyquist frequency of an even n. The samples of a row within the disc
 * are a run that starts at the column 0.
 */
class slice_disc
{
public:
	/**
	 * @brief Construct the disc of a slice.
	 *
	 * @param extent The extent n of the slice.
	 * @param last_shell The last shell within the disc. A negative one
	 * leaves the disc empty.
	 */
	slice_disc(std::size_t extent, std::ptrdiff_t last_shell);

	/**
	 * @brief Get the extent of the slice.
	 *
	 * @return std::size_t The extent n.
	 */
	std::size_t get_extent() const noexcept;

	/**
	 * @brief Get the last shell within the disc.
	 *
	 * @return std::ptrdiff_t The shell.
	 */
	std::ptrdiff_t get_last_shell() const noexcept;

	/**
	 * @brief Get the frequency along y of a row.
	 *
	 * @param row The row, as the half spectrum stores it.
	 * @return std::ptrdiff_t The signed frequency.
	 */
	std::ptrdiff_t get_frequency(std::size_t row) const noexcept;

	/**
	 * @brief Get the number of samples of a row within the disc.
	 *
	 * @param row The row, as the half spectrum stores it.
	 * @return std::ptrdiff_t The length of its run from the column 0.
	 */
	std::ptrdiff_t get_column_count(std::size_t row) const noexcept;

private:
	std::size_t m_extent;
	std::ptrdiff_t m_last_shell;
	std::vector<std::int32_t> m_column_counts;
};

} // namespace cpu
} // namespace rexlib
