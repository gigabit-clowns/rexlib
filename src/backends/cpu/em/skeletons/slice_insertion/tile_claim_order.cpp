// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/em/skeletons/slice_insertion/tile_claim_order.hpp>

#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numeric>

namespace rexlib
{
namespace cpu
{

namespace
{

const std::size_t sampled_slice_count = 8;
const std::ptrdiff_t grid_extent = 32;

std::size_t store(double frequency, std::ptrdiff_t extent) noexcept
{
	const auto index = static_cast<std::ptrdiff_t>(std::lround(frequency));
	return static_cast<std::size_t>(((index % extent) + extent) % extent);
}

void estimate_slice(
	const slice_entry &entry,
	const volume_tiling &tiling,
	std::ptrdiff_t volume_extent,
	std::uint64_t *estimates
) noexcept
{
	const auto last_shell = entry.get_last_shell();
	if (last_shell < 0)
	{
		return;
	}

	const auto radius = static_cast<double>(last_shell) + 0.5;
	const auto step = std::max<std::ptrdiff_t>(
		1,
		(2 * last_shell + 1) / grid_extent
	);
	const auto &frame = entry.get_frame();
	for (auto k_y = -last_shell; k_y <= last_shell; k_y += step)
	{
		for (auto k_x = -last_shell; k_x <= last_shell; k_x += step)
		{
			const auto x = static_cast<double>(k_x);
			const auto y = static_cast<double>(k_y);
			if (x * x + y * y > radius * radius)
			{
				continue;
			}

			const auto frequency = frame.map(x, y);
			if (frequency[0] < 0.0)
			{
				continue;
			}

			++estimates[tiling.find_tile(
				store(frequency[2], volume_extent),
				store(frequency[1], volume_extent)
			)];
		}
	}
}

} // anonymous namespace

tile_claim_order::tile_claim_order(
	span<const slice_entry> entries,
	std::size_t accumulator_count,
	const volume_tiling &tiling,
	std::size_t volume_extent
)
	: m_tasks(accumulator_count * tiling.get_tile_count())
{
	REXLIB_ASSERT(accumulator_count > 0);
	REXLIB_ASSERT(entries.size() % accumulator_count == 0);

	const auto tile_count = tiling.get_tile_count();
	const auto slice_count = entries.size() / accumulator_count;
	const auto sampled = std::min(slice_count, sampled_slice_count);
	std::vector<std::uint64_t> estimates(m_tasks.size(), 0);
	for (std::size_t accumulator = 0; accumulator < accumulator_count;
		++accumulator)
	{
		for (std::size_t i = 0; i < sampled; ++i)
		{
			const auto slice = i * slice_count / sampled;
			estimate_slice(
				entries[accumulator * slice_count + slice],
				tiling,
				static_cast<std::ptrdiff_t>(volume_extent),
				estimates.data() + accumulator * tile_count
			);
		}
	}

	std::iota(m_tasks.begin(), m_tasks.end(), std::size_t(0));
	std::stable_sort(
		m_tasks.begin(),
		m_tasks.end(),
		[&estimates](std::size_t lhs, std::size_t rhs)
		{
			return estimates[lhs] > estimates[rhs];
		}
	);
}

std::size_t tile_claim_order::get_task_count() const noexcept
{
	return m_tasks.size();
}

std::size_t tile_claim_order::get_task(std::size_t position) const noexcept
{
	REXLIB_ASSERT(position < m_tasks.size());

	return m_tasks[position];
}

} // namespace cpu
} // namespace rexlib
