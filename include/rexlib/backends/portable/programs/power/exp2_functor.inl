// SPDX-License-Identifier: GPL-3.0-only

#include "exp2_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T exp2_functor::operator()(T x) const noexcept
{
	using std::exp2;
	return exp2(x);
}

} // namespace portable
} // namespace rexlib
