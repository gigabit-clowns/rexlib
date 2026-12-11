// SPDX-License-Identifier: GPL-3.0-only

#include "sum_reducer.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T sum_arithmetic::combine(T x, T y) noexcept
{
	return sum_of(x, y);
}

REXLIB_PORTABLE_FUNCTION inline
int sum_arithmetic::neutral() noexcept
{
	return 0;
}

} // namespace portable
} // namespace rexlib
