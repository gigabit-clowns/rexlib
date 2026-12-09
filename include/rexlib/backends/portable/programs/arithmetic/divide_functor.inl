// SPDX-License-Identifier: GPL-3.0-only

#include "divide_functor.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T divide_functor::operator()(T x, T y) const noexcept
{
	return static_cast<T>(x / y);
}

} // namespace portable
} // namespace rexlib
