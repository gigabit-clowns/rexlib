// SPDX-License-Identifier: GPL-3.0-only

#include "round_functor.hpp"

#include "../../numerical/rounding.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T round_functor::operator()(T x) const noexcept
{
	return round_half_to_even(x);
}

} // namespace portable
} // namespace rexlib
