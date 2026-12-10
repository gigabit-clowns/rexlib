// SPDX-License-Identifier: GPL-3.0-only

#include "asinh_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T asinh_functor::operator()(T x) const noexcept
{
	using std::asinh;
	return asinh(x);
}

} // namespace portable
} // namespace rexlib
