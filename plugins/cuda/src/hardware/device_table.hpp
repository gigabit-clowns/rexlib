// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "stream_use_events.hpp"

#include <cstddef>
#include <memory>
#include <mutex>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief An array of values derived on the host, copied once into memory of
 * one device and only read from then on, which streams share.
 *
 * It is made when a program is built, and is complete on the device before
 * the constructor returns, so a kernel on any stream of the device may read
 * it from then on. Each launch that reads it reserves an event before it
 * and records its use after it, and the destructor waits for those uses
 * before it frees the memory: a queue keeps the buffers of a command alive
 * past its submit, not its program.
 *
 * Its memory is not the caching allocator's, as a cuFFT plan's is not.
 */
class device_table
{
public:
	/**
	 * @brief Copy values into memory of a device.
	 *
	 * Blocks until the copy is done. The copy goes through a stream of its
	 * own, which waits for no other work of the device.
	 *
	 * @param ordinal Ordinal of the device.
	 * @param values The values. May be null when @p size is zero.
	 * @param size The size of the values, in bytes.
	 *
	 * @throws std::bad_alloc If the device has no memory for the values.
	 * @throws error If they could not be copied.
	 */
	device_table(int ordinal, const void *values, std::size_t size);
	device_table(const device_table &other) = delete;
	device_table(device_table &&other) = delete;
	~device_table();

	device_table& operator=(const device_table &other) = delete;
	device_table& operator=(device_table &&other) = delete;

	/**
	 * @brief Get the ordinal of the device the values are on.
	 *
	 * @return int The ordinal.
	 */
	int get_ordinal() const noexcept;

	/**
	 * @brief Get the size of the values.
	 *
	 * @return std::size_t Bytes.
	 */
	std::size_t get_size() const noexcept;

	/**
	 * @brief Get the values on the device.
	 *
	 * @return const void* Their device pointer, null when there are none.
	 */
	const void* get_data() const noexcept;

	/**
	 * @brief Hand out the event of a read about to be issued.
	 *
	 * Thread safe. Called before the read is issued; the event is handed
	 * back to @ref record_use after it.
	 *
	 * @return An event that is not recorded.
	 * @throws error If an event could not be queried or created.
	 */
	std::unique_ptr<event> reserve_use() const;

	/**
	 * @brief Record that the work issued so far on a stream reads the
	 * values.
	 *
	 * Thread safe.
	 *
	 * @param stream A stream of the device, with the device current.
	 * @param use The event that @ref reserve_use handed out.
	 * @throws error If the use could not be recorded.
	 */
	void record_use(cudaStream_t stream, std::unique_ptr<event> use) const;

private:
	int m_ordinal;
	std::size_t m_size;
	void *m_data;
	mutable std::mutex m_mutex;
	mutable stream_use_events m_uses;
};

} // namespace cuda
} // namespace rexlib
