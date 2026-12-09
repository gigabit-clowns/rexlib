// SPDX-License-Identifier: GPL-3.0-only

#include "sign_functor.hpp"

#include "../../numerical/sign.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T sign_functor::operator()(T x) const noexcept
{
	return sign_of(x);
}

} // namespace portable
} // namespace rexlib
