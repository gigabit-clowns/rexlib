// SPDX-License-Identifier: GPL-3.0-only

#include "not_equal_functor.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
bool not_equal_functor::operator()(T x, T y) const noexcept
{
	return x != y;
}

} // namespace portable
} // namespace rexlib
