// SPDX-License-Identifier: GPL-3.0-only

#include "merge_sorted.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

namespace rexlib
{
namespace cpu
{

template <typename Entry, typename Before>
inline
void merge_sorted(
	const Entry *first,
	const Entry *first_end,
	const Entry *second,
	const Entry *second_end,
	Entry *output,
	const Before &before
) noexcept
{
	const auto interleave =
		first != first_end &&
		second != second_end &&
		before(*second, *(first_end - 1));
	if (interleave)
	{
		while (first != first_end && second != second_end)
		{
			const std::array<const Entry*, 2> heads = {{ first, second }};
			const auto taken =
				static_cast<std::size_t>(before(*second, *first));
			*output = *heads[taken];
			++output;
			first += 1 - taken;
			second += taken;
		}
	}

	output = std::copy(first, first_end, output);
	std::copy(second, second_end, output);
}

} // namespace cpu
} // namespace rexlib
