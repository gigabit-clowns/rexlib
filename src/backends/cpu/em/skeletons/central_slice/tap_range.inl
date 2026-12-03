// SPDX-License-Identifier: GPL-3.0-only

#include "tap_range.hpp"

#include <algorithm>

namespace rexlib
{
namespace cpu
{

inline
tap_range::tap_range(std::ptrdiff_t begin, std::ptrdiff_t end) noexcept
	: m_begin(begin)
	, m_end(end)
{
}

inline
tap_range tap_range::clip(
	std::ptrdiff_t first,
	std::ptrdiff_t count,
	std::ptrdiff_t lower,
	std::ptrdiff_t upper
) noexcept
{
	return tap_range(
		std::max<std::ptrdiff_t>(0, lower - first),
		std::min(count, upper - first + 1)
	);
}

inline
std::ptrdiff_t tap_range::get_begin() const noexcept
{
	return m_begin;
}

inline
std::ptrdiff_t tap_range::get_end() const noexcept
{
	return m_end;
}

inline
bool tap_range::is_empty() const noexcept
{
	return m_end <= m_begin;
}

} // namespace cpu
} // namespace rexlib
