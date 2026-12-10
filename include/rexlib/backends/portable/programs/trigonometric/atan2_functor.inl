// SPDX-License-Identifier: GPL-3.0-only

#include "atan2_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T atan2_functor::operator()(T y, T x) const noexcept
{
	using std::atan2;
	return atan2(y, x);
}

} // namespace portable
} // namespace rexlib
