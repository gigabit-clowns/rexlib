// SPDX-License-Identifier: GPL-3.0-only

#include "prepared_slice_volume_set.hpp"

#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
prepared_slice_volume_set<T>::prepared_slice_volume_set(
	std::vector<std::ptrdiff_t> offsets,
	std::size_t extent,
	std::size_t guard
)
	: m_offsets(std::move(offsets))
	, m_volumes()
	, m_guard(guard)
{
	m_volumes.reserve(m_offsets.size());
	for (std::size_t volume = 0; volume < m_offsets.size(); ++volume)
	{
		m_volumes.emplace_back(extent, guard);
	}
}

template <typename T>
inline
void prepared_slice_volume_set<T>::fill(
	const complex_type *operand,
	const std::array<std::ptrdiff_t, 3> &strides,
	const loop_schedule &schedule
)
{
	for (std::size_t volume = 0; volume < m_volumes.size(); ++volume)
	{
		m_volumes[volume].fill(operand + m_offsets[volume], strides, schedule);
	}
}

template <typename T>
inline
const prepared_slice_volume<T>& prepared_slice_volume_set<T>::find(
	std::ptrdiff_t offset
) const noexcept
{
	const auto found =
		std::lower_bound(m_offsets.begin(), m_offsets.end(), offset);
	REXLIB_ASSERT(found != m_offsets.end() && *found == offset);
	return m_volumes[static_cast<std::size_t>(found - m_offsets.begin())];
}

template <typename T>
inline
std::size_t prepared_slice_volume_set<T>::get_guard() const noexcept
{
	return m_guard;
}

} // namespace cpu
} // namespace rexlib
