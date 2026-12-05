// SPDX-License-Identifier: GPL-3.0-only

#include "softmax_kernel.hpp"

namespace rexlib
{
namespace cpu
{

inline
auto softmax_kernel::make_reduction(
	std::size_t /*pass*/,
	const statistics_type& /*previous*/
) const noexcept -> reduction_type
{
	return reduction_type();
}

template <typename Value>
inline
softmax_map_kernel softmax_kernel::make_map(
	const statistics_type &statistics,
	const std::tuple<const Value*>& /*inputs*/
) const noexcept
{
	return softmax_map_kernel(statistics[0], statistics[1]);
}

} // namespace cpu
} // namespace rexlib
