// SPDX-License-Identifier: GPL-3.0-only

#include "expm1_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T expm1_functor::operator()(T x) const noexcept
{
	using std::expm1;
	return expm1(x);
}

} // namespace portable
} // namespace rexlib
