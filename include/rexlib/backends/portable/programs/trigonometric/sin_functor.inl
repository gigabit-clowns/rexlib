// SPDX-License-Identifier: GPL-3.0-only

#include "sin_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T sin_functor::operator()(T x) const noexcept
{
	using std::sin;
	return sin(x);
}

} // namespace portable
} // namespace rexlib
