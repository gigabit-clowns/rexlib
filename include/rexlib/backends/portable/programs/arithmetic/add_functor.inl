// SPDX-License-Identifier: GPL-3.0-only

#include "add_functor.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T add_functor::operator()(T x, T y) const noexcept
{
	return sum_of(x, y);
}

} // namespace portable
} // namespace rexlib
