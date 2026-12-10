// SPDX-License-Identifier: GPL-3.0-only

#include "left_shift_functor.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T left_shift_functor::operator()(T value, T count) const noexcept
{
	return static_cast<T>(to_wrapping(value) << count);
}

} // namespace portable
} // namespace rexlib
