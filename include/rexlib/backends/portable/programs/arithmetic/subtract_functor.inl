// SPDX-License-Identifier: GPL-3.0-only

#include "subtract_functor.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T subtract_functor::operator()(T x, T y) const noexcept
{
	return difference_of(x, y);
}

} // namespace portable
} // namespace rexlib
