// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/attributes.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The order of the entries of a sort: that of their values.
 *
 * @tparam Order The order of the values. `order.branchless(x, y)` tells,
 * without a branch, whether a value goes before another, and it does not
 * for two equal values.
 */
template <typename Order>
class sort_entry_order
{
public:
	/**
	 * @brief Construct the order.
	 *
	 * @param order The order of the values.
	 */
	explicit sort_entry_order(Order order) noexcept;

	/**
	 * @brief Tell whether an entry goes before another.
	 *
	 * @tparam Entry The type of the entries, such as value_sort_entry.
	 * @param x The first entry.
	 * @param y The second entry.
	 * @return bool Whether the value of @p x goes before that of @p y.
	 */
	template <typename Entry>
	bool operator()(const Entry &x, const Entry &y) const noexcept;

private:
	REXLIB_NO_UNIQUE_ADDRESS Order m_order;
};

} // namespace cpu
} // namespace rexlib

#include "sort_entry_order.inl"
