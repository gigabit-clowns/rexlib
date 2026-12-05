// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The values that size the tiles and the summed slices of an
 * insertion.
 */
class slice_insertion_tuning
{
public:
	/**
	 * @brief Construct the tuning the programs use.
	 *
	 * The tile byte budget, the tiles per thread and the sum byte budget
	 * are the ones `config.hpp` states.
	 */
	slice_insertion_tuning() noexcept;

	/**
	 * @brief Construct a tuning.
	 *
	 * @param tile_byte_budget The bytes a tile of the accumulators may take.
	 * @param tiles_per_thread The number of tiles wanted per thread at
	 * least.
	 * @param sum_byte_budget The bytes the summed slices of an insertion
	 * may take at a time.
	 */
	slice_insertion_tuning(
		std::size_t tile_byte_budget,
		std::size_t tiles_per_thread,
		std::size_t sum_byte_budget
	) noexcept;

	std::size_t get_tile_byte_budget() const noexcept;
	std::size_t get_tiles_per_thread() const noexcept;
	std::size_t get_sum_byte_budget() const noexcept;

private:
	std::size_t m_tile_byte_budget;
	std::size_t m_tiles_per_thread;
	std::size_t m_sum_byte_budget;
};

} // namespace cpu
} // namespace rexlib
