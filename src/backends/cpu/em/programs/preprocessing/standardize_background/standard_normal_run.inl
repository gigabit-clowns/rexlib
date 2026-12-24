// SPDX-License-Identifier: GPL-3.0-only

#include "standard_normal_run.hpp"

#include <rexlib/backends/portable/random/standard_normal.hpp>
#include <rexlib/core/platform/constexpr.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace rexlib
{
namespace cpu
{

inline
standard_normal_run::standard_normal_run()
	: m_log(resolve_run_function<double>(unary_elementary_function::log))
	, m_sincos(resolve_run_function<double>(sincos_elementary_function()))
{
}

inline
void standard_normal_run::operator()(
	std::uint64_t key,
	const std::uint64_t *counters,
	std::size_t count,
	double *values
) const
{
	// A guess. It is not tuned to any machine.
	REXLIB_CONST_CONSTEXPR std::size_t block_size = 64;

	// NOLINTBEGIN(cppcoreguidelines-pro-type-member-init)
	std::array<std::size_t, block_size> pairs;
	std::array<double, block_size> logarithms;
	std::array<double, block_size> angles;
	std::array<double, block_size> sines;
	std::array<double, block_size> cosines;
	// NOLINTEND(cppcoreguidelines-pro-type-member-init)
	for (std::size_t begin = 0; begin < count; begin += block_size)
	{
		const auto size = std::min<std::size_t>(count - begin, block_size);
		const auto *block_counters = counters + begin;

		std::size_t pair_count = 0;
		for (std::size_t i = 0; i < size; ++i)
		{
			const auto block = block_counters[i] / 2;
			if (i == 0 || block != block_counters[i - 1] / 2)
			{
				const auto arguments =
					portable::standard_normal_arguments(key, block);
				logarithms[pair_count] = arguments[0];
				angles[pair_count] = arguments[1];
				++pair_count;
			}
			pairs[i] = pair_count - 1;
		}

		m_log(logarithms.data(), logarithms.data(), pair_count);
		m_sincos(sines.data(), cosines.data(), angles.data(), pair_count);

		for (std::size_t i = 0; i < size; ++i)
		{
			const auto pair = pairs[i];
			const auto radius = std::sqrt(-2.0 * logarithms[pair]);
			values[begin + i] = radius *
				(block_counters[i] % 2 == 0 ? cosines[pair] : sines[pair]);
		}
	}
}

} // namespace cpu
} // namespace rexlib
