// SPDX-License-Identifier: GPL-3.0-only

#include "acosh_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T acosh_functor::operator()(T x) const noexcept
{
	using std::acosh;
	return acosh(x);
}

} // namespace portable
} // namespace rexlib
