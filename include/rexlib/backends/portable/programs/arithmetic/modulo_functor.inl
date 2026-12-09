// SPDX-License-Identifier: GPL-3.0-only

#include "modulo_functor.hpp"

#include "../../numerical/floor_division.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T modulo_functor::operator()(T x, T y) const noexcept
{
	return floor_mod(x, y);
}

} // namespace portable
} // namespace rexlib
