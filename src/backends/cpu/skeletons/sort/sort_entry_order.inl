// SPDX-License-Identifier: GPL-3.0-only

#include "sort_entry_order.hpp"

#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename Order>
inline
sort_entry_order<Order>::sort_entry_order(Order order) noexcept
	: m_order(std::move(order))
{
}

template <typename Order>
template <typename Entry>
inline
bool sort_entry_order<Order>::operator()(
	const Entry &x,
	const Entry &y
) const noexcept
{
	return m_order.branchless(x.get_value(), y.get_value());
}

} // namespace cpu
} // namespace rexlib
