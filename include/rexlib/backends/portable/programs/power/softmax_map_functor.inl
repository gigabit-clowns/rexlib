// SPDX-License-Identifier: GPL-3.0-only

#include "softmax_map_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T softmax_map_functor::operator()(
	T value,
	softmax_statistics<T> statistics
) const noexcept
{
	using std::exp;

	return exp(value - statistics.largest) / statistics.divisor;
}

} // namespace portable
} // namespace rexlib
