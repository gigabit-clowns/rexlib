// SPDX-License-Identifier: GPL-3.0-only

#include "atanh_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T atanh_functor::operator()(T x) const noexcept
{
	using std::atanh;
	return atanh(x);
}

} // namespace portable
} // namespace rexlib
