// SPDX-License-Identifier: GPL-3.0-only

#include "greater_equal_functor.hpp"

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION inline
bool greater_equal_functor::operator()(bool x, bool y) const noexcept
{
	return x || !y;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
bool greater_equal_functor::operator()(T x, T y) const noexcept
{
	return x >= y;
}

} // namespace portable
} // namespace rexlib
