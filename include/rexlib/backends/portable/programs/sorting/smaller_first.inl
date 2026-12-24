// SPDX-License-Identifier: GPL-3.0-only

#include "smaller_first.hpp"

#include "../../numerical/ordering.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
bool smaller_first::operator()(T x, T y) const noexcept
{
	return exceeds(y, x);
}

} // namespace portable
} // namespace rexlib
