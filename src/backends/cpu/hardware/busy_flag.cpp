// SPDX-License-Identifier: GPL-3.0-only

#include "busy_flag.hpp"

namespace rexlib
{
namespace cpu
{

busy_flag::busy_flag() noexcept
	: m_raised(false)
{
}

bool busy_flag::try_lock() noexcept
{
	return !m_raised.exchange(true, std::memory_order_acquire);
}

void busy_flag::unlock() noexcept
{
	m_raised.store(false, std::memory_order_release);
}

} // namespace cpu
} // namespace rexlib
