// SPDX-License-Identifier: GPL-3.0-only

#include "device_table.hpp"

#include "device_guard.hpp"
#include "error.hpp"
#include "event.hpp"

#include "../logger.hpp"

#include <exception>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

void copy_to_device(void *destination, const void *source, std::size_t size)
{
	// The copy runs on a stream of its own, which is waited for.
	cudaStream_t stream = nullptr;
	REXLIB_CUDA_CHECK(
		cudaStreamCreateWithFlags(&stream, cudaStreamNonBlocking)
	);
	try
	{
		REXLIB_CUDA_CHECK(
			cudaMemcpyAsync(
				destination,
				source,
				size,
				cudaMemcpyHostToDevice,
				stream
			)
		);
		REXLIB_CUDA_CHECK( cudaStreamSynchronize(stream) );
	}
	catch (...)
	{
		REXLIB_CUDA_CHECK_NO_THROW( cudaStreamSynchronize(stream) );
		REXLIB_CUDA_CHECK_NO_THROW( cudaStreamDestroy(stream) );
		throw;
	}
	REXLIB_CUDA_CHECK( cudaStreamDestroy(stream) );
}

} // anonymous namespace

device_table::device_table(
	int ordinal,
	const void *values,
	std::size_t size
)
	: m_ordinal(ordinal)
	, m_size(size)
	, m_data(nullptr)
	, m_mutex()
	, m_uses(ordinal)
{
	if (size == 0)
	{
		return;
	}

	const device_guard guard(ordinal);
	REXLIB_CUDA_CHECK_ALLOCATION( cudaMalloc(&m_data, size) );
	try
	{
		copy_to_device(m_data, values, size);
	}
	catch (...)
	{
		REXLIB_CUDA_CHECK_NO_THROW( cudaFree(m_data) );
		throw;
	}
}

device_table::~device_table()
{
	try
	{
		m_uses.wait();
	}
	catch (const std::exception &exception)
	{
		REXLIB_CUDA_LOG_ERROR(
			"Waiting for the reads of a device table failed in "
			"~device_table(): {}",
			exception.what()
		);
	}

	if (m_data != nullptr)
	{
		const device_guard guard(m_ordinal);
		REXLIB_CUDA_CHECK_NO_THROW( cudaFree(m_data) );
	}
}

int device_table::get_ordinal() const noexcept
{
	return m_ordinal;
}

std::size_t device_table::get_size() const noexcept
{
	return m_size;
}

const void* device_table::get_data() const noexcept
{
	return m_data;
}

std::unique_ptr<event> device_table::reserve_use() const
{
	const std::lock_guard<std::mutex> lock(m_mutex);
	return m_uses.reserve();
}

void device_table::record_use(
	cudaStream_t stream,
	std::unique_ptr<event> use
) const
{
	const std::lock_guard<std::mutex> lock(m_mutex);
	m_uses.record(stream, std::move(use));
}

} // namespace cuda
} // namespace rexlib
