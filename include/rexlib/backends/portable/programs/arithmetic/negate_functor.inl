// SPDX-License-Identifier: GPL-3.0-only

#include "negate_functor.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T negate_functor::operator()(T x) const noexcept
{
	return static_cast<T>(-x);
}

} // namespace portable
} // namespace rexlib
