// SPDX-License-Identifier: GPL-3.0-only

#include "minimum_functor.hpp"

#include "../../numerical/ordering.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T minimum_functor::operator()(T x, T y) const noexcept
{
	return minimum_of(x, y);
}

} // namespace portable
} // namespace rexlib
