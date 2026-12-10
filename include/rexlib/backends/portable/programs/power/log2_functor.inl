// SPDX-License-Identifier: GPL-3.0-only

#include "log2_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T log2_functor::operator()(T x) const noexcept
{
	using std::log2;
	return log2(x);
}

} // namespace portable
} // namespace rexlib
