// SPDX-License-Identifier: GPL-3.0-only

#include "sqrt_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T sqrt_functor::operator()(T x) const noexcept
{
	using std::sqrt;
	return sqrt(x);
}

} // namespace portable
} // namespace rexlib
