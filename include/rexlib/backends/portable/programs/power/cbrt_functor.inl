// SPDX-License-Identifier: GPL-3.0-only

#include "cbrt_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T cbrt_functor::operator()(T x) const noexcept
{
	using std::cbrt;
	return cbrt(x);
}

} // namespace portable
} // namespace rexlib
