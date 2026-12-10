// SPDX-License-Identifier: GPL-3.0-only

#include "tanh_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T tanh_functor::operator()(T x) const noexcept
{
	using std::tanh;
	return tanh(x);
}

} // namespace portable
} // namespace rexlib
