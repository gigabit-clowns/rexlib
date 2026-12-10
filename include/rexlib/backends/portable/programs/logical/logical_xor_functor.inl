// SPDX-License-Identifier: GPL-3.0-only

#include "logical_xor_functor.hpp"

#include "../../numerical/boolean_cast.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
bool logical_xor_functor::operator()(T x, T y) const noexcept
{
	return boolean_cast(x) != boolean_cast(y);
}

} // namespace portable
} // namespace rexlib
