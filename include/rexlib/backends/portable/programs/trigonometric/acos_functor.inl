// SPDX-License-Identifier: GPL-3.0-only

#include "acos_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T acos_functor::operator()(T x) const noexcept
{
	using std::acos;
	return acos(x);
}

} // namespace portable
} // namespace rexlib
