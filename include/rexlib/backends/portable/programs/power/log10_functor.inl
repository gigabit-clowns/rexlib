// SPDX-License-Identifier: GPL-3.0-only

#include "log10_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T log10_functor::operator()(T x) const noexcept
{
	using std::log10;
	return log10(x);
}

} // namespace portable
} // namespace rexlib
