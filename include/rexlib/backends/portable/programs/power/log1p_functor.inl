// SPDX-License-Identifier: GPL-3.0-only

#include "log1p_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T log1p_functor::operator()(T x) const noexcept
{
	using std::log1p;
	return log1p(x);
}

} // namespace portable
} // namespace rexlib
