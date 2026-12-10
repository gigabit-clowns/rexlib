// SPDX-License-Identifier: GPL-3.0-only

#include "floor_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T floor_functor::operator()(T x) const noexcept
{
	using std::floor;
	return floor(x);
}

} // namespace portable
} // namespace rexlib
