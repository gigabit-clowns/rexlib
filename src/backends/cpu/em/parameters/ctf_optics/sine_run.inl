// SPDX-License-Identifier: GPL-3.0-only

#include "sine_run.hpp"

#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/core/platform/constexpr.hpp>

#include <algorithm>
#include <array>
#include <cstdint>

namespace rexlib
{
namespace cpu
{

template <typename T, typename Phase, typename Output>
inline
void evaluate_sine_run(
	unary_run_function<T> sine,
	const Phase &phase,
	std::size_t count,
	Output values
)
{
	// A guess. It is not tuned to any machine.
	REXLIB_CONST_CONSTEXPR std::size_t block_size = 64;

	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init)
	std::array<T, block_size> phases;
	for (std::size_t begin = 0; begin < count; begin += block_size)
	{
		const auto first = static_cast<T>(begin);
		const auto size = static_cast<std::int32_t>(
			std::min<std::size_t>(count - begin, block_size)
		);
		for (std::int32_t i = 0; i < size; ++i)
		{
			phases[i] = phase(first + static_cast<T>(i));
		}
		sine(phases.data(), phases.data(), static_cast<std::size_t>(size));
		for (std::int32_t i = 0; i < size; ++i)
		{
			const auto position = static_cast<std::ptrdiff_t>(begin) + i;
			store(&values[position], phases[i]);
		}
	}
}

} // namespace cpu
} // namespace rexlib
