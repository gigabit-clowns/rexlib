// SPDX-License-Identifier: GPL-3.0-only

#include "tan_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T tan_functor::operator()(T x) const noexcept
{
	using std::tan;
	return tan(x);
}

} // namespace portable
} // namespace rexlib
