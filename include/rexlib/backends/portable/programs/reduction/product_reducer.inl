// SPDX-License-Identifier: GPL-3.0-only

#include "product_reducer.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T product_arithmetic::combine(T x, T y) noexcept
{
	return product_of(x, y);
}

REXLIB_PORTABLE_FUNCTION inline
int product_arithmetic::neutral() noexcept
{
	return 1;
}

} // namespace portable
} // namespace rexlib
