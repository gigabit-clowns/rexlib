// SPDX-License-Identifier: GPL-3.0-only

#include "spectrum_transfer_table.hpp"

#include <cstddef>

namespace rexlib
{
namespace cpu
{

spectrum_transfer_table::spectrum_transfer_table(
	const operand_core &core,
	const slice_disc &disc
)
	: m_core(core)
	, m_disc(disc)
{
}

const operand_core& spectrum_transfer_table::get_core() const noexcept
{
	return m_core;
}

const slice_disc& spectrum_transfer_table::get_disc() const noexcept
{
	return m_disc;
}

bool spectrum_transfer_table::is_contiguous() const noexcept
{
	return
		m_core.get_stride(1) == 1 &&
		m_core.get_stride(0) ==
			static_cast<std::ptrdiff_t>(m_core.get_extent(1));
}

} // namespace cpu
} // namespace rexlib
