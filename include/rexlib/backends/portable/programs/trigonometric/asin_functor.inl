// SPDX-License-Identifier: GPL-3.0-only

#include "asin_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T asin_functor::operator()(T x) const noexcept
{
	using std::asin;
	return asin(x);
}

} // namespace portable
} // namespace rexlib
