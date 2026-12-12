// SPDX-License-Identifier: GPL-3.0-only

#include "softmax_statistics_reducer.hpp"

#include <cmath>
#include <limits>

namespace rexlib
{
namespace portable
{

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
softmax_statistics<typename A::value_type>
softmax_statistics_reducer::finalize(
	A accumulator,
	std::size_t /*count*/
) const noexcept
{
	using V = typename A::value_type;
	using std::isfinite;

	const auto divisor = isfinite(accumulator.largest)
		? static_cast<V>(1.0 + accumulator.sum)
		: std::numeric_limits<V>::quiet_NaN();
	return softmax_statistics<V>{ accumulator.largest, divisor };
}

} // namespace portable
} // namespace rexlib
