// SPDX-License-Identifier: GPL-3.0-only

#include "sign_bit_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
bool sign_bit_functor::operator()(T x) const noexcept
{
	using std::signbit;
	return signbit(x);
}

} // namespace portable
} // namespace rexlib
