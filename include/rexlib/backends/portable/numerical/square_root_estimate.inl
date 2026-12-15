// SPDX-License-Identifier: GPL-3.0-only

#include "square_root_estimate.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION inline
std::uint64_t estimate_square_root(std::uint64_t value) noexcept
{
	if (value < (std::uint64_t(1) << 32))
	{
		const auto narrow = static_cast<float>(static_cast<std::uint32_t>(value));
		return static_cast<std::uint32_t>(std::rint(std::sqrt(narrow)));
	}

	return static_cast<std::uint64_t>(
		std::llround(std::sqrt(static_cast<double>(value)))
	);
}

} // namespace portable
} // namespace rexlib
