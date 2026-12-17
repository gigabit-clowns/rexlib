// SPDX-License-Identifier: GPL-3.0-only

#include "prepared_volumes.hpp"

#include "../../../hardware/device_table.hpp"
#include "../../../hardware/error.hpp"
#include "../../../hardware/event.hpp"
#include "../../../logger.hpp"

#include <rexlib/core/dispatch/program_cache.hpp>

#include <boost/container_hash/hash.hpp>

#include <atomic>
#include <cstdint>
#include <exception>
#include <memory>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The fills of every prepared_volumes of the process.
std::atomic<std::size_t>& get_total_fills() noexcept
{
	static std::atomic<std::size_t> fills(0);
	return fills;
}

} // anonymous namespace

prepared_volumes::prepared_volumes(int ordinal)
	: m_ordinal(ordinal)
	, m_mutex()
	, m_volumes()
	, m_textures()
	, m_extent(0)
	, m_type(numerical_type::complex_float32)
	, m_fill_count(0)
	, m_source()
	, m_filled()
	, m_uses(ordinal)
{
}

prepared_volumes::~prepared_volumes()
{
	try
	{
		wait();
	}
	catch (const std::exception &exception)
	{
		REXLIB_CUDA_LOG_ERROR(
			"Waiting for the reads of prepared volumes failed in "
			"~prepared_volumes(): {}",
			exception.what()
		);
	}
}

std::size_t prepared_volumes::get_fill_count() const
{
	const std::lock_guard<std::mutex> lock(m_mutex);
	return m_fill_count;
}

std::size_t prepared_volumes::get_total_fill_count() noexcept
{
	return get_total_fills().load();
}

void prepared_volumes::check_device() const
{
	int device = 0;
	REXLIB_CUDA_CHECK( cudaGetDevice(&device) );
	if (device != m_ordinal)
	{
		throw std::invalid_argument(
			"prepared_volumes::read: The volumes are of another device."
		);
	}
}

void prepared_volumes::wait() const
{
	if (m_filled != nullptr)
	{
		m_filled->wait();
	}
	m_uses.wait();
}

bool prepared_volumes::fits(
	const prepared_volumes_source &source
) const noexcept
{
	return m_textures != nullptr &&
		m_volumes.size() == source.offsets.size() &&
		m_extent == source.extent &&
		m_type == source.type;
}

bool prepared_volumes::holds(
	const prepared_volumes_source &source
) const noexcept
{
	return m_source.has_value() &&
		source.volume.has_contents_of(m_source->volume) &&
		source.offsets == m_source->offsets &&
		source.extent == m_source->extent &&
		source.type == m_source->type;
}

void prepared_volumes::make(const prepared_volumes_source &source)
{
	m_textures.reset();
	m_volumes.clear();

	std::vector<volume_texture> volumes;
	const auto count = source.offsets.size();
	volumes.reserve(count);
	std::vector<cudaTextureObject_t> textures;
	textures.reserve(2 * count);
	for (std::size_t volume = 0; volume < count; ++volume)
	{
		volumes.emplace_back(m_ordinal, source.extent, source.type);
		textures.push_back(volumes.back().get_point_texture());
		textures.push_back(volumes.back().get_linear_texture());
	}

	m_textures = std::make_shared<device_table>(
		m_ordinal,
		textures.data(),
		textures.size() * sizeof(cudaTextureObject_t)
	);
	m_volumes = std::move(volumes);
	m_extent = source.extent;
	m_type = source.type;
}

void prepared_volumes::begin_fill(cudaStream_t stream) const
{
	// The fill rewrites what the reads still running and an earlier fill on
	// another stream use.
	m_uses.wait_on(stream);
	if (m_filled != nullptr)
	{
		REXLIB_CUDA_CHECK(
			cudaStreamWaitEvent(stream, m_filled->get_handle(), 0)
		);
	}
}

void prepared_volumes::end_fill(cudaStream_t stream)
{
	if (m_filled == nullptr)
	{
		m_filled = std::make_unique<event>(m_ordinal);
	}
	++m_fill_count;
	++get_total_fills();
	REXLIB_CUDA_CHECK( cudaEventRecord(m_filled->get_handle(), stream) );
}

void prepared_volumes::wait_for_fill(cudaStream_t stream) const
{
	// The volumes hold a source only once a fill was recorded.
	REXLIB_CUDA_CHECK(
		cudaStreamWaitEvent(stream, m_filled->get_handle(), 0)
	);
}

prepared_volumes_key::prepared_volumes_key(int ordinal) noexcept
	: m_ordinal(ordinal)
{
}

std::size_t prepared_volumes_key::hash() const noexcept
{
	std::size_t seed = 0;
	boost::hash_combine(seed, m_ordinal);
	return seed;
}

bool prepared_volumes_key::equals(
	const program_cache_key &other
) const noexcept
{
	// The cache compares only keys of the same type.
	return m_ordinal ==
		static_cast<const prepared_volumes_key&>(other).m_ordinal;
}

bool can_prepare_volumes(std::size_t extent) noexcept
{
	const auto shape = volume_texture::get_shape(extent);
	const auto limit = std::uint64_t(1) << 32;
	return static_cast<std::uint64_t>(shape[0]) * shape[1] * shape[2] < limit;
}

std::shared_ptr<prepared_volumes> find_prepared_volumes(
	program_cache *cache,
	int ordinal
)
{
	if (cache != nullptr)
	{
		const prepared_volumes_key key(ordinal);
		if (const auto found = cache->touch(key))
		{
			return std::static_pointer_cast<prepared_volumes>(found);
		}
	}

	auto result = std::make_shared<prepared_volumes>(ordinal);
	if (cache != nullptr)
	{
		cache->store(std::make_unique<prepared_volumes_key>(ordinal), result);
	}
	return result;
}

} // namespace cuda
} // namespace rexlib
