// SPDX-License-Identifier: GPL-3.0-only

#include "slice_shell.hpp"
#include "../../../numerical/rounded_square_root.hpp"

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION inline
std::int32_t get_slice_shell(
	std::int32_t extent,
	std::int32_t k_x,
	std::int32_t k_y
) noexcept
{
	const auto half = extent / 2;
	if (
		extent % 2 == 0 &&
		(k_x == half || k_x == -half || k_y == half || k_y == -half)
	)
	{
		return -1;
	}

	const auto shell = rounded_square_root(k_x * k_x + k_y * k_y);
	return shell <= half ? shell : -1;
}

} // namespace portable
} // namespace rexlib
