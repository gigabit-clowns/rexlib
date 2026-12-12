// SPDX-License-Identifier: GPL-3.0-only

#include "ranks_before.hpp"

namespace rexlib
{
namespace portable
{

template <typename Order, typename T>
REXLIB_PORTABLE_FUNCTION inline
bool ranks_before(
	const Order &order,
	const T &x,
	const std::int64_t &x_position,
	const T &y,
	const std::int64_t &y_position
) noexcept
{
	if (order(x, y))
	{
		return true;
	}
	return !order(y, x) && x_position < y_position;
}

} // namespace portable
} // namespace rexlib
