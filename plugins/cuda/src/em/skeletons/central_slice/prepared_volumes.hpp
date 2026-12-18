// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "volume_texture.hpp"

#include "../../../hardware/stream_use_events.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_cache_key.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

#include <cuda_runtime_api.h>

namespace rexlib
{

class program_cache;

namespace cuda
{

class device_table;
class event;

/**
 * @brief What a launch wants prepared: the volume operand, where each of
 * its volumes starts in it, their extent and their type.
 */
struct prepared_volumes_source
{
	/// The volume operand, with the stamp of the launch.
	operand_descriptor volume;
	/// Where each volume starts in the operand, in bytes, in the order of
	/// the table of textures.
	std::vector<std::int64_t> offsets;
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
 * A read fills the volumes unless they hold what the fill would write:
 * the source they were filled from, whose operand still holds what it held
 * (operand_descriptor::has_contents_of). A fill forgets the source it
 * replaces before it starts, and keeps the new one once it is issued whole.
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
	 * their fill if they do not hold it.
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
	/**
	 * @brief Get the number of fills issued so far by every prepared_volumes
	 * of the process.
	 *
	 * A test that launches through a dispatcher, whose program cache holds
	 * the prepared volumes, counts the fills with it.
	 *
	 * @return std::size_t The number of fills.
	 */
	static std::size_t get_total_fill_count() noexcept;

private:
	int m_ordinal;
	mutable std::mutex m_mutex;
	std::vector<volume_texture> m_volumes;
	std::shared_ptr<const device_table> m_textures;
	std::size_t m_extent;
	numerical_type m_type;
	std::size_t m_fill_count;
	/// What the volumes hold, once a fill was issued whole.
	std::optional<prepared_volumes_source> m_source;
	/// Recorded after each fill, also one that threw.
	std::unique_ptr<event> m_filled;
	/// One event after each read that may still run.
	stream_use_events m_uses;

	void check_device() const;
	void wait() const;
	bool fits(const prepared_volumes_source &source) const noexcept;
	bool holds(const prepared_volumes_source &source) const noexcept;
	void make(const prepared_volumes_source &source);
	void begin_fill(cudaStream_t stream) const;
	void end_fill(cudaStream_t stream);
	void wait_for_fill(cudaStream_t stream) const;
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

/**
 * @brief Tell whether the volumes of an extent can be prepared.
 *
 * @param extent The extent N of a volume along each axis.
 * @return bool Whether the prepared form of a volume has fewer than 2^32
 * elements.
 */
bool can_prepare_volumes(std::size_t extent) noexcept;

/**
 * @brief Find the prepared volumes of a device, which its programs share.
 *
 * @param cache The cache that keeps them, or null.
 * @param ordinal The device.
 * @return std::shared_ptr<prepared_volumes> The cache's, made and stored
 * if it had none; without a cache, new ones.
 */
std::shared_ptr<prepared_volumes> find_prepared_volumes(
	program_cache *cache,
	int ordinal
);

} // namespace cuda
} // namespace rexlib

#include "prepared_volumes.inl"
