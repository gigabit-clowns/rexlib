// SPDX-License-Identifier: GPL-3.0-only

#include "cosh_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T cosh_functor::operator()(T x) const noexcept
{
	using std::cosh;
	return cosh(x);
}

} // namespace portable
} // namespace rexlib
