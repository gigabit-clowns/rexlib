// SPDX-License-Identifier: GPL-3.0-only

#include "copysign_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T copysign_functor::operator()(T magnitude, T sign) const noexcept
{
	using std::copysign;
	return copysign(magnitude, sign);
}

} // namespace portable
} // namespace rexlib
