// SPDX-License-Identifier: GPL-3.0-only

#include "square_functor.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T square_functor::operator()(T x) const noexcept
{
	return product_of(x, x);
}

} // namespace portable
} // namespace rexlib
