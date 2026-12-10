// SPDX-License-Identifier: GPL-3.0-only

#include "right_shift_functor.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T right_shift_functor::operator()(T value, T count) const noexcept
{
	return static_cast<T>(value >> count);
}

} // namespace portable
} // namespace rexlib
