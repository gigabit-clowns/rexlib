// SPDX-License-Identifier: GPL-3.0-only

#include "shell_weights.hpp"

#include <cmath>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
void fill_shell_weights(
	const T *radial,
	std::ptrdiff_t radial_stride,
	std::ptrdiff_t last_shell,
	std::ptrdiff_t k_y,
	std::ptrdiff_t begin,
	std::int32_t count,
	T *weights
) noexcept
{
	// The shell round(|k|) of the samples of a row never decreases along
	// it, and is found without a square root: (s + 1/2)^2 <= |k|^2 moves to
	// the next shell, that is 4 s^2 + 4 s + 1 <= 4 |k|^2 in integers.
	const auto row = static_cast<std::int64_t>(k_y);
	const auto last = static_cast<std::int64_t>(last_shell);
	const auto first = static_cast<std::int64_t>(begin);
	auto shell = static_cast<std::int64_t>(std::floor(
		std::sqrt(static_cast<double>(first * first + row * row)) + 0.5
	));
	for (std::int32_t i = 0; i < count; ++i)
	{
		const auto k_x = first + i;
		const auto quadruple_norm = 4 * (k_x * k_x + row * row);
		while (4 * shell * shell + 4 * shell + 1 <= quadruple_norm)
		{
			++shell;
		}
		weights[i] = shell <= last
			? radial[static_cast<std::ptrdiff_t>(shell) * radial_stride]
			: T(0);
	}
}

} // namespace cpu
} // namespace rexlib
