// SPDX-License-Identifier: GPL-3.0-only

#include "where_functor.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T where_functor::operator()(
	bool condition,
	T on_true,
	T on_false
) const noexcept
{
	return condition ? on_true : on_false;
}

} // namespace portable
} // namespace rexlib
