// SPDX-License-Identifier: GPL-3.0-only

#include "content_stamp_source.hpp"

namespace rexlib
{

namespace
{

// The value of the stamp of no known contents, which is never given.
const std::uint64_t unknown_value = 0;

std::uint64_t make_value() noexcept
{
	// Shared by every source, so that two memories never give the same
	// stamp. At a value per nanosecond it wraps after five centuries.
	static std::atomic<std::uint64_t> last(unknown_value);
	return last.fetch_add(1, std::memory_order_relaxed) + 1;
}

} // anonymous namespace

content_stamp_source::content_stamp_source(bool known) noexcept
	: m_value(known ? make_value() : unknown_value)
{
}

content_stamp content_stamp_source::get() const noexcept
{
	return content_stamp(m_value.load(std::memory_order_acquire));
}

void content_stamp_source::renew() noexcept
{
	auto current = m_value.load(std::memory_order_acquire);
	if (current == unknown_value)
	{
		return;
	}

	// Exchanged rather than stored, so that a revocation that arrives in
	// between is not undone.
	const auto renewed = make_value();
	bool exchanged = false;
	while (!exchanged && current != unknown_value)
	{
		exchanged = m_value.compare_exchange_weak(
			current,
			renewed,
			std::memory_order_acq_rel,
			std::memory_order_acquire
		);
	}
}

void content_stamp_source::revoke() noexcept
{
	m_value.store(unknown_value, std::memory_order_release);
}

} // namespace rexlib
