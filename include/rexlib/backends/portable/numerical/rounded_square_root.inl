// SPDX-License-Identifier: GPL-3.0-only

#include "rounded_square_root.hpp"

#include <cmath>
#include <cstdint>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T rounded_square_root(T value) noexcept
{
	const auto target = static_cast<std::uint64_t>(value);

	// The estimate is off by one at most, and the loops settle it.
	auto root = static_cast<std::uint64_t>(
		std::llround(std::sqrt(static_cast<double>(target)))
	);
	while (root * (root + 1) < target)
	{
		++root;
	}
	while (root > 0 && root * (root - 1) >= target)
	{
		--root;
	}

	return static_cast<T>(root);
}

} // namespace portable
} // namespace rexlib
