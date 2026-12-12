// SPDX-License-Identifier: GPL-3.0-only

#include "top_selection_heap.hpp"

#include <rexlib/backends/portable/programs/sorting/ranks_before.hpp>

#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename Order, typename T>
inline
top_selection_heap<Order, T>::top_selection_heap(
	Order order,
	T *values,
	std::ptrdiff_t value_stride,
	std::int64_t *indices,
	std::ptrdiff_t index_stride,
	std::size_t count
) noexcept
	: m_order(std::move(order))
	, m_values(values)
	, m_value_stride(value_stride)
	, m_indices(indices)
	, m_index_stride(index_stride)
	, m_count(count)
{
}

template <typename Order, typename T>
inline
void top_selection_heap<Order, T>::build() noexcept
{
	for (auto start = m_count / 2; start > 0; --start)
	{
		const auto position = start - 1;
		const T value = *get_value(position);
		sift_down(position, value, *get_index(position), m_count);
	}
}

template <typename Order, typename T>
inline
void top_selection_heap<Order, T>::replace_worst(
	const T &value,
	std::int64_t index
) noexcept
{
	sift_down(0, value, index, m_count);
}

template <typename Order, typename T>
inline
bool top_selection_heap<Order, T>::offer(
	const T &value,
	std::int64_t index
) noexcept
{
	if (m_count == 0 || !goes_before(load(&value), index, 0))
	{
		return false;
	}

	sift_down(0, value, index, m_count);
	return true;
}

template <typename Order, typename T>
inline
void top_selection_heap<Order, T>::sort() noexcept
{
	for (auto size = m_count; size > 1; --size)
	{
		const auto last = size - 1;
		const T value = *get_value(last);
		const auto index = *get_index(last);
		*get_value(last) = *get_value(0);
		*get_index(last) = *get_index(0);
		sift_down(0, value, index, last);
	}
}

template <typename Order, typename T>
inline
bool top_selection_heap<Order, T>::goes_before(
	const compute_type &value,
	std::int64_t index,
	std::size_t position
) const noexcept
{
	return portable::ranks_before(
		m_order,
		value,
		index,
		load(get_value(position)),
		*get_index(position)
	);
}

template <typename Order, typename T>
inline
void top_selection_heap<Order, T>::sift_down(
	std::size_t start,
	const T &value,
	std::int64_t index,
	std::size_t size
) noexcept
{
	if (start >= size)
	{
		return;
	}

	const auto moved = load(&value);
	auto hole = start;
	for (;;)
	{
		auto child = 2 * hole + 1;
		if (child >= size)
		{
			break;
		}

		const auto sibling = child + 1;
		const auto sibling_is_worse =
			sibling < size &&
			goes_before(load(get_value(child)), *get_index(child), sibling);
		if (sibling_is_worse)
		{
			child = sibling;
		}

		if (!goes_before(moved, index, child))
		{
			break;
		}

		*get_value(hole) = *get_value(child);
		*get_index(hole) = *get_index(child);
		hole = child;
	}

	*get_value(hole) = value;
	*get_index(hole) = index;
}

template <typename Order, typename T>
inline
T* top_selection_heap<Order, T>::get_value(
	std::size_t position
) const noexcept
{
	return m_values + static_cast<std::ptrdiff_t>(position) * m_value_stride;
}

template <typename Order, typename T>
inline
std::int64_t* top_selection_heap<Order, T>::get_index(
	std::size_t position
) const noexcept
{
	return
		m_indices + static_cast<std::ptrdiff_t>(position) * m_index_stride;
}

} // namespace cpu
} // namespace rexlib
