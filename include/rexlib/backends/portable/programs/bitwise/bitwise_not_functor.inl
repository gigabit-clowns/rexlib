// SPDX-License-Identifier: GPL-3.0-only

#include "bitwise_not_functor.hpp"

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION inline
bool bitwise_not_functor::operator()(bool x) const noexcept
{
	return !x;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T bitwise_not_functor::operator()(T x) const noexcept
{
	return static_cast<T>(~x);
}

} // namespace portable
} // namespace rexlib
