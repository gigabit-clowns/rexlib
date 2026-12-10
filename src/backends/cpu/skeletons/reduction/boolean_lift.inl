// SPDX-License-Identifier: GPL-3.0-only

#include "boolean_lift.hpp"

#include <rexlib/backends/portable/numerical/boolean_cast.hpp>

namespace rexlib
{
namespace cpu
{

template <typename Accumulator, typename T>
inline
Accumulator boolean_lift::apply(const T &value) noexcept
{
	return portable::boolean_cast(value);
}

} // namespace cpu
} // namespace rexlib
