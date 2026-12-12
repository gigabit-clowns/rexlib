// SPDX-License-Identifier: GPL-3.0-only

#include "along_axis_position.hpp"

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION inline
std::int64_t along_axis_position(
	std::int64_t index,
	std::int64_t extent
) noexcept
{
	const auto wrapped = index < 0 ? index + extent : index;
	const auto last = extent - 1;
	const auto above = wrapped < 0 ? std::int64_t(0) : wrapped;
	return above > last ? last : above;
}

} // namespace portable
} // namespace rexlib
