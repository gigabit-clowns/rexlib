// SPDX-License-Identifier: GPL-3.0-only

#include "chunk_range.hpp"

#include <algorithm>

namespace rexlib
{
namespace cpu
{

void compute_chunk_range(
	std::size_t count,
	std::size_t chunk_count,
	std::size_t chunk,
	std::size_t &begin,
	std::size_t &end
) noexcept
{
	const auto quotient = count / chunk_count;
	const auto remainder = count % chunk_count;

	begin = chunk*quotient + std::min(chunk, remainder);
	end = begin + quotient;
	if (chunk < remainder)
	{
		++end;
	}
}

} // namespace cpu
} // namespace rexlib
