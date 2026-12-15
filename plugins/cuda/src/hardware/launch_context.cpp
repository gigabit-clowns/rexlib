// SPDX-License-Identifier: GPL-3.0-only

#include "launch_context.hpp"

#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

launch_context::launch_context(
	cudaStream_t stream,
	std::shared_ptr<const device_profile> profile,
	span<const content_stamp> input_stamps
)
	: m_stream(stream)
	, m_profile(std::move(profile))
	, m_input_stamps(input_stamps)
{
	if (!m_profile)
	{
		throw std::invalid_argument(
			"launch_context: Expected the profile of a device."
		);
	}
}

cudaStream_t launch_context::get_stream() const noexcept
{
	return m_stream;
}

const device_profile& launch_context::get_profile() const noexcept
{
	return *m_profile;
}

content_stamp launch_context::get_input_stamp(
	std::size_t input
) const noexcept
{
	return input < m_input_stamps.size()
		? m_input_stamps[input]
		: content_stamp();
}

} // namespace cuda
} // namespace rexlib
