// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_tuning.hpp"

#include <backends/cpu/config.hpp>

namespace rexlib
{
namespace cpu
{

slice_matching_tuning::slice_matching_tuning() noexcept
	: slice_matching_tuning(
		REXLIB_SLICE_MATCHING_TRANSFER_BYTE_BUDGET,
		REXLIB_SLICE_MATCHING_SUM_BYTE_BUDGET,
		REXLIB_SLICE_MATCHING_SLICES_PER_THREAD
	)
{
}

slice_matching_tuning::slice_matching_tuning(
	std::size_t transfer_byte_budget,
	std::size_t sum_byte_budget,
	std::size_t slices_per_thread
) noexcept
	: m_transfer_byte_budget(transfer_byte_budget)
	, m_sum_byte_budget(sum_byte_budget)
	, m_slices_per_thread(slices_per_thread)
{
}

std::size_t slice_matching_tuning::get_transfer_byte_budget() const noexcept
{
	return m_transfer_byte_budget;
}

std::size_t slice_matching_tuning::get_sum_byte_budget() const noexcept
{
	return m_sum_byte_budget;
}

std::size_t slice_matching_tuning::get_slices_per_thread() const noexcept
{
	return m_slices_per_thread;
}

} // namespace cpu
} // namespace rexlib
