// SPDX-License-Identifier: GPL-3.0-only

#include "prepared_volumes.hpp"

#include "../../../hardware/device_table.hpp"
#include "../../../hardware/event.hpp"
#include "../../../logger.hpp"

#include <utility>

namespace rexlib
{
namespace cuda
{

template <typename Fill, typename Read>
inline
void prepared_volumes::read(
	const prepared_volumes_source &source,
	cudaStream_t stream,
	Fill &&fill,
	Read &&read
)
{
	check_device();
	const std::lock_guard<std::mutex> lock(m_mutex);

	if (!fits(source))
	{
		// The reads and the fill still running use the arrays.
		m_source.reset();
		wait();
		make(source);
	}

	if (holds(source))
	{
		wait_for_fill(stream);
	}
	else
	{
		// Nothing stands for the volumes until their fill is issued whole.
		m_source.reset();
		begin_fill(stream);
		try
		{
			for (std::size_t volume = 0; volume < m_volumes.size(); ++volume)
			{
				fill(volume, m_volumes[volume].get_surface());
			}
		}
		catch (...)
		{
			// The volumes filled before the failure were issued.
			try
			{
				end_fill(stream);
			}
			catch (...)
			{
				REXLIB_CUDA_LOG_ERROR(
					"prepared_volumes::read: The end of a failed fill could "
					"not be recorded."
				);
			}
			throw;
		}
		end_fill(stream);
		m_source = source;
	}

	auto use = m_uses.reserve();
	try
	{
		read(static_cast<const cudaTextureObject_t*>(m_textures->get_data()));
	}
	catch (...)
	{
		// The kernels issued before the failure read the volumes.
		try
		{
			m_uses.record(stream, std::move(use));
		}
		catch (...)
		{
			REXLIB_CUDA_LOG_ERROR(
				"prepared_volumes::read: The reads of a failed launch could "
				"not be recorded."
			);
		}
		throw;
	}
	m_uses.record(stream, std::move(use));
}

} // namespace cuda
} // namespace rexlib
