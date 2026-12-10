// SPDX-License-Identifier: GPL-3.0-only

#include "exp_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T exp_functor::operator()(T x) const noexcept
{
	using std::exp;
	return exp(x);
}

} // namespace portable
} // namespace rexlib
