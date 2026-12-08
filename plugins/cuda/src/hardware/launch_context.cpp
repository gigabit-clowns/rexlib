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
	std::shared_ptr<const device_profile> profile
)
	: m_stream(stream)
	, m_profile(std::move(profile))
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

} // namespace cuda
} // namespace rexlib
