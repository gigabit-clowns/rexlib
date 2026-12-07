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
 * @brief The shell of every sample of a slice.
 *
 * A slice of extent n is a half spectrum of n rows of n / 2 + 1 samples.
 * The shell of the sample of the frequency k is |k| rounded to the nearest
 * integer, with halves up. The shells of the corners exceed n / 2.
 */
class slice_shell_map
{
public:
	/**
	 * @brief Construct the map of a slice.
	 *
	 * @param extent The extent n of the slice.
	 */
	explicit slice_shell_map(std::size_t extent);

	/**
	 * @brief Get the extent of the slice.
	 *
	 * @return std::size_t The extent n.
	 */
	std::size_t get_extent() const noexcept;

	/**
	 * @brief Get the shells of a row.
	 *
	 * @param row The row, as the half spectrum stores it.
	 * @return const std::int32_t* The shell of each of the n / 2 + 1
	 * samples of the row.
	 */
	const std::int32_t* get_row(std::size_t row) const noexcept;

private:
	std::size_t m_extent;
	std::vector<std::int32_t> m_shells;
};

} // namespace cpu
} // namespace rexlib
