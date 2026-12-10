// SPDX-License-Identifier: GPL-3.0-only

#include "trunc_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T trunc_functor::operator()(T x) const noexcept
{
	using std::trunc;
	return trunc(x);
}

} // namespace portable
} // namespace rexlib
