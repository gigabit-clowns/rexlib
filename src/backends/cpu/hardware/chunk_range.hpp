// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Get the half-open range of iterations one chunk covers.
 *
 * A range of iterations is cut into consecutive chunks. The first
 * `count % chunk_count` chunks are one iteration longer than the rest, so
 * no chunk is empty when there are at least as many iterations as chunks.
 *
 * @param count The number of iterations.
 * @param chunk_count The number of chunks. Not zero.
 * @param chunk The chunk, less than @p chunk_count.
 * @param begin Receives the first iteration of the chunk.
 * @param end Receives the iteration past the last one of the chunk.
 */
void compute_chunk_range(
	std::size_t count,
	std::size_t chunk_count,
	std::size_t chunk,
	std::size_t &begin,
	std::size_t &end
) noexcept;

} // namespace cpu
} // namespace rexlib
