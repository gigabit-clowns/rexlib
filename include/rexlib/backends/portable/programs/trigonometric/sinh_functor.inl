// SPDX-License-Identifier: GPL-3.0-only

#include "sinh_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T sinh_functor::operator()(T x) const noexcept
{
	using std::sinh;
	return sinh(x);
}

} // namespace portable
} // namespace rexlib
