// SPDX-License-Identifier: GPL-3.0-only

#include "maximum_functor.hpp"

#include "../../numerical/ordering.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T maximum_functor::operator()(T x, T y) const noexcept
{
	return maximum_of(x, y);
}

} // namespace portable
} // namespace rexlib
