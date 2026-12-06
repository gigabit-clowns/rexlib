// SPDX-License-Identifier: GPL-3.0-only

#include "scan_run.hpp"

namespace rexlib
{
namespace cpu
{

template <std::size_t OperandCount>
inline
scan_run<OperandCount>::scan_run() noexcept
	: m_offsets()
	, m_count(0)
{
}

template <std::size_t OperandCount>
inline
scan_run<OperandCount>::scan_run(
	const offsets_type &offsets,
	std::size_t count
) noexcept
	: m_offsets(offsets)
	, m_count(count)
{
}

template <std::size_t OperandCount>
inline
std::ptrdiff_t
scan_run<OperandCount>::get_offset(std::size_t operand) const noexcept
{
	return m_offsets[operand];
}

template <std::size_t OperandCount>
inline
std::size_t scan_run<OperandCount>::get_count() const noexcept
{
	return m_count;
}

} // namespace cpu
} // namespace rexlib
