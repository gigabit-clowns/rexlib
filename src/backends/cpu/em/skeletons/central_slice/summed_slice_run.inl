// SPDX-License-Identifier: GPL-3.0-only

#include "summed_slice_run.hpp"

#include <rexlib/core/platform/assert.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
summed_slice_run<T>::summed_slice_run(std::size_t extent, std::size_t size)
	: m_table_size(extent / 2 + 1 + extent)
	, m_sums(size, summed_slice<T>(extent))
	, m_entries(size)
	, m_phases(size * m_table_size)
{
	m_states.reserve(size);
	for (const auto &sum : m_sums)
	{
		m_states.emplace_back(sum);
	}
}

template <typename T>
inline
std::size_t summed_slice_run<T>::get_size() const noexcept
{
	return m_sums.size();
}

template <typename T>
inline
summed_slice<T>& summed_slice_run<T>::get_sum(std::size_t index) noexcept
{
	REXLIB_ASSERT(index < m_sums.size());
	return m_sums[index];
}

template <typename T>
inline
const summed_slice<T>&
summed_slice_run<T>::get_sum(std::size_t index) const noexcept
{
	REXLIB_ASSERT(index < m_sums.size());
	return m_sums[index];
}

template <typename T>
inline
const typename summed_slice_run<T>::state_type&
summed_slice_run<T>::get_state(std::size_t index) const noexcept
{
	REXLIB_ASSERT(index < m_states.size());
	return m_states[index];
}

template <typename T>
inline
typename summed_slice_run<T>::complex_type*
summed_slice_run<T>::get_phases(std::size_t index) noexcept
{
	REXLIB_ASSERT(index < m_sums.size());
	return m_phases.data() + index * m_table_size;
}

template <typename T>
inline
const typename summed_slice_run<T>::complex_type*
summed_slice_run<T>::get_phases(std::size_t index) const noexcept
{
	REXLIB_ASSERT(index < m_sums.size());
	return m_phases.data() + index * m_table_size;
}

template <typename T>
inline
void summed_slice_run<T>::set_entry(
	std::size_t index,
	const slice_entry &entry
) noexcept
{
	REXLIB_ASSERT(index < m_entries.size());
	m_entries[index] = entry;
}

template <typename T>
inline
const slice_entry&
summed_slice_run<T>::get_entry(std::size_t index) const noexcept
{
	REXLIB_ASSERT(index < m_entries.size());
	return m_entries[index];
}

template <typename T>
inline
span<const slice_entry>
summed_slice_run<T>::get_entries(std::size_t count) const noexcept
{
	REXLIB_ASSERT(count <= m_entries.size());
	return make_span(m_entries.data(), count);
}

} // namespace cpu
} // namespace rexlib
