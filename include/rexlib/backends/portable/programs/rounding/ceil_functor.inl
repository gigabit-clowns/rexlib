// SPDX-License-Identifier: GPL-3.0-only

#include "ceil_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T ceil_functor::operator()(T x) const noexcept
{
	using std::ceil;
	return ceil(x);
}

} // namespace portable
} // namespace rexlib
