// SPDX-License-Identifier: GPL-3.0-only

#include "bitwise_and_functor.hpp"

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION inline
bool bitwise_and_functor::operator()(bool x, bool y) const noexcept
{
	return x && y;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T bitwise_and_functor::operator()(T x, T y) const noexcept
{
	return static_cast<T>(x & y);
}

} // namespace portable
} // namespace rexlib
