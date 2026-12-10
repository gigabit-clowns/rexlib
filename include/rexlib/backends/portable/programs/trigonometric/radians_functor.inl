// SPDX-License-Identifier: GPL-3.0-only

#include "radians_functor.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T radians_functor::operator()(T x) const noexcept
{
	return x * T(0.017453292519943295769236907684886);
}

} // namespace portable
} // namespace rexlib
