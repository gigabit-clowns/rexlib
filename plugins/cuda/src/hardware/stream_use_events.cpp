// SPDX-License-Identifier: GPL-3.0-only

#include "stream_use_events.hpp"

#include "error.hpp"
#include "event.hpp"

#include <rexlib/core/platform/assert.hpp>

#include <utility>

namespace rexlib
{
namespace cuda
{

stream_use_events::stream_use_events(int ordinal) noexcept
	: m_ordinal(ordinal)
	, m_pending()
	, m_idle()
{
}

stream_use_events::~stream_use_events() = default;

std::unique_ptr<event> stream_use_events::reserve()
{
	// The events of uses that are done are taken back first, so that as
	// many are kept as uses may still run.
	for (auto it = m_pending.begin(); it != m_pending.end();)
	{
		if ((*it)->is_signaled())
		{
			m_idle.push_back(std::move(*it));
			it = m_pending.erase(it);
		}
		else
		{
			++it;
		}
	}

	if (m_idle.empty())
	{
		return std::make_unique<event>(m_ordinal);
	}
	auto reserved = std::move(m_idle.back());
	m_idle.pop_back();
	return reserved;
}

void stream_use_events::record(
	cudaStream_t stream,
	std::unique_ptr<event> use
)
{
	REXLIB_ASSERT(use != nullptr);
	// Kept as pending before it is recorded: an event never recorded counts
	// as done.
	m_pending.push_back(std::move(use));
	REXLIB_CUDA_CHECK(
		cudaEventRecord(m_pending.back()->get_handle(), stream)
	);
}

void stream_use_events::wait() const
{
	for (const auto &pending : m_pending)
	{
		pending->wait();
	}
}

void stream_use_events::wait_on(cudaStream_t stream) const
{
	for (const auto &pending : m_pending)
	{
		REXLIB_CUDA_CHECK(
			cudaStreamWaitEvent(stream, pending->get_handle(), 0)
		);
	}
}

} // namespace cuda
} // namespace rexlib
