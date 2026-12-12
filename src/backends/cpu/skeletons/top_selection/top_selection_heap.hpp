// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/core/platform/attributes.hpp>

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The elements a selection keeps of one line, held as a heap.
 *
 * The elements are in two strided arrays: their values and the positions
 * they were taken from along the line. An element goes before another when
 * it ranks before it, as portable::ranks_before tells: when the order puts
 * its value first, or when the order puts neither value first and its
 * position is the smaller one. No two elements of a line have the same
 * position, so of any two one goes before the other.
 *
 * As a heap, the first element is the one every other goes before: the
 * worst of those kept. The heap does not own the arrays.
 *
 * @tparam Order The order of the selection, invoked as order(x, y) with
 * two values in the computation type of the elements. It tells whether x
 * goes before y, and it does not for two equal values.
 * @tparam T The element type of the values.
 */
template <typename Order, typename T>
class top_selection_heap
{
public:
	/**
	 * @brief Construct the heap over the elements kept.
	 *
	 * @param order The order of the selection.
	 * @param values The value of the first element.
	 * @param value_stride The stride of the values, in elements.
	 * @param indices The position of the first element.
	 * @param index_stride The stride of the positions, in elements.
	 * @param count The number of elements kept.
	 */
	top_selection_heap(
		Order order,
		T *values,
		std::ptrdiff_t value_stride,
		std::int64_t *indices,
		std::ptrdiff_t index_stride,
		std::size_t count
	) noexcept;

	/**
	 * @brief Arrange the elements, in any order, as a heap.
	 */
	void build() noexcept;

	/**
	 * @brief Replace the worst element kept by another.
	 *
	 * The elements are a heap before the call and after it. Nothing is
	 * done when no element is kept.
	 *
	 * @param value The value of the new element.
	 * @param index The position of the new element along the line.
	 */
	void replace_worst(const T &value, std::int64_t index) noexcept;

	/**
	 * @brief Offer an element to the heap.
	 *
	 * The element replaces the worst one kept when it goes before it. The
	 * elements are a heap before the call and after it.
	 *
	 * @param value The value of the element offered.
	 * @param index The position of the element offered along the line.
	 * @return true The element is kept.
	 * @return false The element is not kept, and no element that goes
	 * after it would be.
	 */
	bool offer(const T &value, std::int64_t index) noexcept;

	/**
	 * @brief Sort the elements of a heap, each before the next.
	 */
	void sort() noexcept;

private:
	using compute_type = typename element_compute_type<T>::type;

	bool goes_before(
		const compute_type &value,
		std::int64_t index,
		std::size_t position
	) const noexcept;

	void sift_down(
		std::size_t start,
		const T &value,
		std::int64_t index,
		std::size_t size
	) noexcept;

	T* get_value(std::size_t position) const noexcept;
	std::int64_t* get_index(std::size_t position) const noexcept;

	REXLIB_NO_UNIQUE_ADDRESS Order m_order;
	T *m_values;
	std::ptrdiff_t m_value_stride;
	std::int64_t *m_indices;
	std::ptrdiff_t m_index_stride;
	std::size_t m_count;
};

} // namespace cpu
} // namespace rexlib

#include "top_selection_heap.inl"
