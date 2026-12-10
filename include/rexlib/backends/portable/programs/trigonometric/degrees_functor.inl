// SPDX-License-Identifier: GPL-3.0-only

#include "degrees_functor.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T degrees_functor::operator()(T x) const noexcept
{
	return x * T(57.295779513082320876798154814105);
}

} // namespace portable
} // namespace rexlib
