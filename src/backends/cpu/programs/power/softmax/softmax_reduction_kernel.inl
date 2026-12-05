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
	double *largest_result,
	double *divisor,
	const Accumulator &largest,
	const double &sum,
	std::size_t /*count*/
) const noexcept
{
	const auto value = static_cast<double>(largest);
	*largest_result = value;
	*divisor = std::isfinite(value)
		? 1.0 + sum
		: std::numeric_limits<double>::quiet_NaN();
}

} // namespace cpu
} // namespace rexlib
