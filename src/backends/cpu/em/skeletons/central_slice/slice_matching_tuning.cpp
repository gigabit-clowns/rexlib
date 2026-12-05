// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_tuning.hpp"

#include <backends/cpu/config.hpp>

namespace rexlib
{
namespace cpu
{

slice_matching_tuning::slice_matching_tuning() noexcept
	: slice_matching_tuning(REXLIB_SLICE_MATCHING_TRANSFER_BYTE_BUDGET)
{
}

slice_matching_tuning::slice_matching_tuning(
	std::size_t transfer_byte_budget
) noexcept
	: m_transfer_byte_budget(transfer_byte_budget)
{
}

std::size_t slice_matching_tuning::get_transfer_byte_budget() const noexcept
{
	return m_transfer_byte_budget;
}

} // namespace cpu
} // namespace rexlib
