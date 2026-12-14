// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "volume_texture.hpp"

#include "../../../hardware/stream_use_events.hpp"

#include <rexlib/core/dispatch/program_cache_key.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>
#include <memory>
#include <mutex>
#include <vector>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

class device_table;
class event;

/**
 * @brief What a launch wants prepared: how many volumes, their extent and
 * their type.
 */
struct prepared_volumes_source
{
	/// The number of volumes.
	std::size_t count;
	/// The extent N of each volume.
	std::size_t extent;
	/// complex_float32 or complex_float64.
	numerical_type type;
};

/**
 * @brief The prepared volumes a device keeps, which streams share.
 *
 * It holds a @ref volume_texture per volume and, on the device, the table
 * of their textures: for each volume its point texture, then its linear
 * one. A read of the volumes is issued under one lock, after a fill that
 * writes them: the fill waits for the reads still running, on the host
 * only when the arrays have to be made again, and a read on another
 * stream waits for the fill.
 *
 * Every read fills the volumes for now: whether they still hold what a
 * launch would write needs the content stamps of the volume operand.
 */
class prepared_volumes
{
public:
	/**
	 * @brief Construct the prepared volumes of a device, with none yet.
	 *
	 * @param ordinal The device.
	 */
	explicit prepared_volumes(int ordinal);
	prepared_volumes(const prepared_volumes &other) = delete;
	prepared_volumes(prepared_volumes &&other) = delete;
	~prepared_volumes();

	prepared_volumes& operator=(const prepared_volumes &other) = delete;
	prepared_volumes& operator=(prepared_volumes &&other) = delete;

	/**
	 * @brief Issue on a stream a read of the volumes of a source, after
	 * their fill.
	 *
	 * Returns once both are issued. A fill that throws leaves the volumes
	 * undefined, and the next read fills them again.
	 *
	 * @tparam Fill Callable as `fill(volume, surface)`, which issues on the
	 * stream the kernels that write the volume of that index through its
	 * surface.
	 * @tparam Read Callable as `read(textures)`, which issues on the stream
	 * the kernels that read the volumes, `textures` being the table of their
	 * textures on the device.
	 * @param source The volumes.
	 * @param stream The stream, of the device of the volumes, which is the
	 * current one.
	 * @param fill Writes a volume.
	 * @param read Reads them.
	 *
	 * @throws std::invalid_argument If the current device is not the one of
	 * the volumes.
	 * @throws std::bad_alloc If the device has no memory for the volumes.
	 * @throws error If the work could not be issued.
	 */
	template <typename Fill, typename Read>
	void read(
		const prepared_volumes_source &source,
		cudaStream_t stream,
		Fill &&fill,
		Read &&read
	);

	/**
	 * @brief Get the number of fills issued so far.
	 *
	 * @return std::size_t The number of reads that filled the volumes.
	 */
	std::size_t get_fill_count() const;

private:
	int m_ordinal;
	mutable std::mutex m_mutex;
	std::vector<volume_texture> m_volumes;
	std::shared_ptr<const device_table> m_textures;
	std::size_t m_extent;
	numerical_type m_type;
	std::size_t m_fill_count;
	/// Recorded after each fill, also one that threw.
	std::unique_ptr<event> m_filled;
	/// One event after each read that may still run.
	stream_use_events m_uses;

	void check_device() const;
	void wait() const;
	bool fits(const prepared_volumes_source &source) const noexcept;
	void make(const prepared_volumes_source &source);
	void begin_fill(cudaStream_t stream) const;
	void end_fill(cudaStream_t stream);
};

/**
 * @brief The key of the prepared volumes of a device in a program cache.
 */
class prepared_volumes_key final
	: public program_cache_key
{
public:
	/**
	 * @brief Construct the key of a device.
	 *
	 * @param ordinal The device.
	 */
	explicit prepared_volumes_key(int ordinal) noexcept;

	std::size_t hash() const noexcept override;
	bool equals(const program_cache_key &other) const noexcept override;

private:
	int m_ordinal;
};

} // namespace cuda
} // namespace rexlib

#include "prepared_volumes.inl"
