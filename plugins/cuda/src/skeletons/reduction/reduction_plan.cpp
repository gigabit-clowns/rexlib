// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_plan.hpp"

#include "../../config.hpp"
#include "../../hardware/device_profile.hpp"

#include <rexlib/core/dispatch/reduction_layout_plan.hpp>

#include <algorithm>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Runs this short are folded by one thread: sharing them costs more than
/// it saves. A guess.
constexpr std::uint64_t shortest_shared_run = 32;

/// Kept elements from which each is folded by one thread: they are enough
/// to fill a device on their own. A guess.
constexpr std::uint64_t kept_count_for_threads = 8192;

/// Kept elements from which each is folded by a warp rather than a block.
/// A guess: enough warps to give every multiprocessor several.
constexpr std::uint64_t kept_count_for_warps = 64;

// The first pass cuts a run into at most THREADS / (kept * rows) chunks, and
// the pass that merges them folds as many as its rows take chunks of CHUNK
// accumulators each. Then one merging pass is always enough: so for a
// block per kept element, for warps from their least kept count, and for
// threads, both before a run is long enough to share and from their least
// kept count.
static_assert(
	REXLIB_CUDA_REDUCTION_THREADS / REXLIB_CUDA_BLOCK_SIZE <=
		std::uint64_t(REXLIB_CUDA_BLOCK_SIZE) * REXLIB_CUDA_REDUCTION_CHUNK,
	"The chunks of a block's runs must fit one merging pass."
);
static_assert(
	REXLIB_CUDA_REDUCTION_THREADS / (kept_count_for_warps * 32) <=
		std::uint64_t(32) * REXLIB_CUDA_REDUCTION_CHUNK,
	"The chunks of a warp's runs must fit one merging pass."
);
static_assert(
	shortest_shared_run <= REXLIB_CUDA_REDUCTION_CHUNK &&
		REXLIB_CUDA_REDUCTION_THREADS / kept_count_for_threads <=
			REXLIB_CUDA_REDUCTION_CHUNK,
	"The chunks of a thread's runs must fit one merging pass."
);

std::vector<std::size_t> make_kept_element_sizes(
	span<const std::size_t> input_element_sizes,
	std::size_t output_element_size
)
{
	std::vector<std::size_t> sizes(
		input_element_sizes.begin(),
		input_element_sizes.end()
	);
	sizes.push_back(output_element_size);
	return sizes;
}

unsigned choose_rows(
	std::uint64_t kept_count,
	std::uint64_t reduced_count
) noexcept
{
	if (
		reduced_count <= shortest_shared_run ||
		kept_count >= kept_count_for_threads
	)
	{
		return 1;
	}
	if (kept_count >= kept_count_for_warps)
	{
		return 32;
	}
	return REXLIB_CUDA_BLOCK_SIZE;
}

std::uint64_t divide_rounding_up(
	std::uint64_t dividend,
	std::uint64_t divisor
) noexcept
{
	return (dividend + divisor - 1) / divisor;
}

} // anonymous namespace

reduction_pass make_reduction_pass(
	std::uint64_t kept_count,
	std::uint64_t reduced_count,
	reduction_source source
) noexcept
{
	reduction_pass pass{};
	pass.rows = choose_rows(kept_count, reduced_count);
	pass.kept_count = kept_count;
	pass.reduced_count = reduced_count;
	pass.source = source;
	pass.sink = reduction_sink::outputs;
	pass.accumulate = false;
	pass.fold_count = reduced_count;

	// As many chunks as threads folding a chunk each fit within the bound,
	// and no more than give each thread a whole chunk to fold.
	const std::uint64_t threads_per_kept = std::max<std::uint64_t>(
		1,
		kept_count * pass.rows
	);
	const auto most_chunks = std::max<std::uint64_t>(
		1,
		REXLIB_CUDA_REDUCTION_THREADS / threads_per_kept
	);
	const auto wanted_chunks = divide_rounding_up(
		reduced_count,
		std::uint64_t(pass.rows) * REXLIB_CUDA_REDUCTION_CHUNK
	);
	const auto chunks = std::max<std::uint64_t>(
		1,
		std::min(wanted_chunks, most_chunks)
	);

	pass.chunk_size = std::max<std::uint64_t>(
		1,
		divide_rounding_up(reduced_count, chunks)
	);
	pass.chunk_count = std::max<std::uint64_t>(
		1,
		divide_rounding_up(reduced_count, pass.chunk_size)
	);
	return pass;
}

unsigned make_reduction_grid_size(
	const reduction_pass &pass,
	const device_profile &profile
) noexcept
{
	const std::uint64_t lanes = REXLIB_CUDA_BLOCK_SIZE / pass.rows;
	const auto items =
		divide_rounding_up(pass.kept_count, lanes) * pass.chunk_count;
	const std::uint64_t filled =
		std::uint64_t(profile.get_multiprocessor_count()) *
		REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR;
	const std::uint64_t limit =
		std::min<std::uint64_t>(filled, profile.get_max_grid_size());

	return static_cast<unsigned>(std::min(items, limit));
}

reduction_plan::reduction_plan(
	const reduction_layout_plan &layouts,
	span<const std::size_t> input_element_sizes,
	std::size_t output_element_size
)
	: m_kept_layout(
		layouts.get_kept_layout(),
		make_span(
			make_kept_element_sizes(input_element_sizes, output_element_size)
		)
	)
	, m_reduced_layout(layouts.get_reduced_layout(), input_element_sizes)
	, m_scratch_slot_count(0)
{
	const auto kept_count = m_kept_layout.get_kernel_element_count();
	const auto reduced_launch_count = m_reduced_layout.get_launch_count();
	const std::uint64_t reduced_count = reduced_launch_count == 0
		? 0
		: m_reduced_layout.get_kernel_element_count();

	auto pass = make_reduction_pass(
		kept_count,
		reduced_count,
		reduction_source::operands
	);
	pass.fold_count = layouts.get_reduction_count();
	if (pass.chunk_count == 1 && reduced_launch_count <= 1)
	{
		m_passes.push_back(pass);
		return;
	}

	// The accumulators of every chunk go to scratch, and a second pass
	// folds them.
	pass.sink = reduction_sink::scratch;
	m_scratch_slot_count = kept_count * pass.chunk_count;
	m_passes.push_back(pass);

	auto merge = make_reduction_pass(
		kept_count,
		pass.chunk_count,
		reduction_source::scratch
	);
	merge.fold_count = pass.fold_count;
	m_passes.push_back(merge);
}

const kernel_layout& reduction_plan::get_kept_layout() const noexcept
{
	return m_kept_layout;
}

const kernel_layout& reduction_plan::get_reduced_layout() const noexcept
{
	return m_reduced_layout;
}

span<const reduction_pass> reduction_plan::get_passes() const noexcept
{
	return make_span(m_passes);
}

std::uint64_t reduction_plan::get_scratch_slot_count() const noexcept
{
	return m_scratch_slot_count;
}

} // namespace cuda
} // namespace rexlib
