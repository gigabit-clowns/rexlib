// SPDX-License-Identifier: GPL-3.0-only

#include "clip_functor.hpp"

#include "../../numerical/ordering.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T clip_functor::operator()(T value, T lower, T upper) const noexcept
{
	return minimum_of(maximum_of(value, lower), upper);
}

} // namespace portable
} // namespace rexlib
