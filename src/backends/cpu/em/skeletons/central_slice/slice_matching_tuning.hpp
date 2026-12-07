// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The values that size the scratch of a slice matching.
 */
class slice_matching_tuning
{
public:
	/**
	 * @brief Construct the tuning the programs use.
	 *
	 * The transfer byte budget, the sum byte budget and the slices per
	 * thread are the ones `config.hpp` states.
	 */
	slice_matching_tuning() noexcept;

	/**
	 * @brief Construct a tuning.
	 *
	 * @param transfer_byte_budget The bytes the transfer images computed
	 * once for a call may take.
	 * @param sum_byte_budget The bytes the sums of the reduced slices of
	 * a kept slice may take at a time.
	 * @param slices_per_thread The number of reduced slices summed at a
	 * time per thread, at most.
	 */
	slice_matching_tuning(
		std::size_t transfer_byte_budget,
		std::size_t sum_byte_budget,
		std::size_t slices_per_thread
	) noexcept;

	/**
	 * @brief Get the bytes the transfer images computed once for a call
	 * may take.
	 *
	 * @return std::size_t The budget.
	 */
	std::size_t get_transfer_byte_budget() const noexcept;

	/**
	 * @brief Get the bytes the sums of the reduced slices of a kept slice
	 * may take at a time.
	 *
	 * @return std::size_t The budget.
	 */
	std::size_t get_sum_byte_budget() const noexcept;

	/**
	 * @brief Get the number of reduced slices summed at a time per thread,
	 * at most.
	 *
	 * @return std::size_t The number of slices.
	 */
	std::size_t get_slices_per_thread() const noexcept;

private:
	std::size_t m_transfer_byte_budget;
	std::size_t m_sum_byte_budget;
	std::size_t m_slices_per_thread;
};

} // namespace cpu
} // namespace rexlib
