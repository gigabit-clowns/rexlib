// SPDX-License-Identifier: GPL-3.0-only

#include "logical_not_functor.hpp"

#include "../../numerical/boolean_cast.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
bool logical_not_functor::operator()(T x) const noexcept
{
	return !boolean_cast(x);
}

} // namespace portable
} // namespace rexlib
