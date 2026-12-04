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
	 * The transfer byte budget is the one `config.hpp` states.
	 */
	slice_matching_tuning() noexcept;

	/**
	 * @brief Construct a tuning.
	 *
	 * @param transfer_byte_budget The bytes the transfer images computed
	 * once for a call may take.
	 */
	explicit slice_matching_tuning(std::size_t transfer_byte_budget) noexcept;

	/**
	 * @brief Get the bytes the transfer images computed once for a call
	 * may take.
	 *
	 * @return std::size_t The budget.
	 */
	std::size_t get_transfer_byte_budget() const noexcept;

private:
	std::size_t m_transfer_byte_budget;
};

} // namespace cpu
} // namespace rexlib
