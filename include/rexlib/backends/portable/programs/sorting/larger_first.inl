// SPDX-License-Identifier: GPL-3.0-only

#include "larger_first.hpp"

#include "../../numerical/ordering.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
bool larger_first::operator()(T x, T y) const noexcept
{
	return exceeds(x, y);
}

} // namespace portable
} // namespace rexlib
