// SPDX-License-Identifier: GPL-3.0-only

#include "atan_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T atan_functor::operator()(T x) const noexcept
{
	using std::atan;
	return atan(x);
}

} // namespace portable
} // namespace rexlib
