// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief An element of a line being sorted, of which the sort gives the
 * value.
 *
 * @tparam T The type the elements are computed in.
 */
template <typename T>
class value_sort_entry
{
public:
	using result_type = T;

	/**
	 * @brief Construct the entry of a zero.
	 */
	value_sort_entry() noexcept;

	/**
	 * @brief Construct the entry of an element.
	 *
	 * @param value The value of the element.
	 * @param position The position of the element along the line. Not kept.
	 */
	value_sort_entry(const T &value, std::size_t position) noexcept;

	/**
	 * @brief Get the value of the element, which it is ordered by.
	 *
	 * @return const T& The value.
	 */
	const T& get_value() const noexcept;

	/**
	 * @brief Get what the sort gives of the element.
	 *
	 * @return result_type The value.
	 */
	result_type get_result() const noexcept;

private:
	T m_value;
};

} // namespace cpu
} // namespace rexlib

#include "value_sort_entry.inl"
