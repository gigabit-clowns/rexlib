// SPDX-License-Identifier: GPL-3.0-only

#include "slice_shell_statistic.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
T slice_shell_statistic::get_skipping_mark() noexcept
{
	return T(0);
}

} // namespace cpu
} // namespace rexlib
