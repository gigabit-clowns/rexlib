// SPDX-License-Identifier: GPL-3.0-only

#include "prepared_slice_volumes.hpp"

#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <array>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
std::shared_ptr<const prepared_slice_volume_set<T>>
prepared_slice_volumes<T>::read(
	const prepared_slice_volumes_source &source,
	const complex_type *operand,
	const loop_schedule &schedule
)
{
	const std::lock_guard<std::mutex> lock(m_mutex);
	if (holds(source))
	{
		return m_volumes;
	}

	// The forms are dropped before the fill, which makes new ones: the
	// forms an earlier read returned stay as they are.
	m_source.reset();
	m_volumes.reset();

	const auto &layout = source.volume.get_layout();
	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	layout.get_extents(extents);
	layout.get_strides(strides);
	const auto rank = extents.size();
	REXLIB_ASSERT(rank >= 3);
	const auto batch_rank = rank - 3;

	// Where each volume starts: every index of the leading axes.
	std::vector<std::ptrdiff_t> offsets = { layout.get_offset() };
	for (std::size_t axis = 0; axis < batch_rank; ++axis)
	{
		std::vector<std::ptrdiff_t> next;
		next.reserve(offsets.size() * extents[axis]);
		for (const auto offset : offsets)
		{
			for (std::size_t index = 0; index < extents[axis]; ++index)
			{
				next.push_back(
					offset + static_cast<std::ptrdiff_t>(index) * strides[axis]
				);
			}
		}
		offsets = std::move(next);
	}
	std::sort(offsets.begin(), offsets.end());
	offsets.erase(std::unique(offsets.begin(), offsets.end()), offsets.end());

	auto volumes = std::make_shared<prepared_slice_volume_set<T>>(
		std::move(offsets), extents[batch_rank], source.guard
	);
	volumes->fill(
		operand,
		{{
			strides[batch_rank],
			strides[batch_rank + 1],
			strides[batch_rank + 2]
		}},
		schedule
	);

	m_volumes = std::move(volumes);
	m_source = std::make_unique<prepared_slice_volumes_source>(source);
	++m_fill_count;
	count_slice_volume_fill();
	return m_volumes;
}

template <typename T>
inline
std::size_t prepared_slice_volumes<T>::get_fill_count() const
{
	const std::lock_guard<std::mutex> lock(m_mutex);
	return m_fill_count;
}

template <typename T>
inline
bool prepared_slice_volumes<T>::holds(
	const prepared_slice_volumes_source &source
) const noexcept
{
	return m_source != nullptr &&
		source.volume.has_contents_of(m_source->volume) &&
		m_source->guard >= source.guard;
}

template <typename T>
inline
std::shared_ptr<prepared_slice_volumes<T>> find_prepared_slice_volumes(
	program_cache *cache
)
{
	const auto type = numerical_type_of<T>::value;
	if (cache != nullptr)
	{
		const prepared_slice_volumes_key key(type);
		if (const auto found = cache->touch(key))
		{
			return std::static_pointer_cast<prepared_slice_volumes<T>>(found);
		}
	}

	auto result = std::make_shared<prepared_slice_volumes<T>>();
	if (cache != nullptr)
	{
		cache->store(
			std::make_unique<prepared_slice_volumes_key>(type), result
		);
	}
	return result;
}

} // namespace cpu
} // namespace rexlib
