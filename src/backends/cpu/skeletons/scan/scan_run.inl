// SPDX-License-Identifier: GPL-3.0-only

#include "scan_run.hpp"

namespace rexlib
{
namespace cpu
{

inline
scan_run::scan_run() noexcept
	: m_result_offset(0)
	, m_value_offset(0)
	, m_count(0)
{
}

inline
scan_run::scan_run(
	std::ptrdiff_t result_offset,
	std::ptrdiff_t value_offset,
	std::size_t count
) noexcept
	: m_result_offset(result_offset)
	, m_value_offset(value_offset)
	, m_count(count)
{
}

inline
std::ptrdiff_t scan_run::get_result_offset() const noexcept
{
	return m_result_offset;
}

inline
std::ptrdiff_t scan_run::get_value_offset() const noexcept
{
	return m_value_offset;
}

inline
std::size_t scan_run::get_count() const noexcept
{
	return m_count;
}

} // namespace cpu
} // namespace rexlib
