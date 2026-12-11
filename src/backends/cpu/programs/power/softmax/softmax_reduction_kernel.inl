// SPDX-License-Identifier: GPL-3.0-only

#include "softmax_reduction_kernel.hpp"

#include <cmath>
#include <limits>

namespace rexlib
{
namespace cpu
{

template <typename Accumulator>
inline
void softmax_reduction_kernel::finalize(
	softmax_statistics *statistics,
	const Accumulator &accumulator,
	std::size_t /*count*/
) const noexcept
{
	const auto value = static_cast<double>(accumulator.largest);
	const auto divisor = std::isfinite(value)
		? 1.0 + accumulator.sum
		: std::numeric_limits<double>::quiet_NaN();
	*statistics = softmax_statistics(value, divisor);
}

} // namespace cpu
} // namespace rexlib
