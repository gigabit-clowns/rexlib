// SPDX-License-Identifier: GPL-3.0-only

#include "dot_reducer.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename A, typename T>
REXLIB_PORTABLE_FUNCTION inline
A dot_reducer::lift(T x, T y) const noexcept
{
	return product_of(static_cast<A>(x), static_cast<A>(y));
}

} // namespace portable
} // namespace rexlib
