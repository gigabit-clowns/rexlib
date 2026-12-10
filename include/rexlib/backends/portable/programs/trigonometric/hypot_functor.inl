// SPDX-License-Identifier: GPL-3.0-only

#include "hypot_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T hypot_functor::operator()(T x, T y) const noexcept
{
	using std::hypot;
	return hypot(x, y);
}

} // namespace portable
} // namespace rexlib
