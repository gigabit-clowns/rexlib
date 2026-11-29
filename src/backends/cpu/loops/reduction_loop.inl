// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_loop.hpp"

#include <backends/cpu/hardware/chunk_range.hpp>
#include <backends/cpu/loops/indices/element_index.hpp>
#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>
#include "loop_schedule.hpp"
#include <backends/cpu/loops/strides/operand_pointers.hpp>
#include "parallel_grain.hpp"
#include "reduction_element_adaptor.hpp"
#include "reduction_loop_runner.hpp"

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/platform/assert.hpp>
#include <rexlib/core/platform/constexpr.hpp>
#include <rexlib/core/platform/attributes.hpp>

#include <algorithm>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cpu
{
namespace detail
{

/**
 * @brief Resolve both layouts' inner strides to tags, and the index run of
 * the reduced layout, and hand them over.
 *
 * Only the inputs take part: the outputs are walked through strides read once
 * into an array, so they cost nothing here. The dispatches together
 * instantiate @p callable up to `3^(2N)` times, where N is the input count,
 * and twice that for a linear index.
 */
template <typename Callable, typename Indexing, std::size_t... Is>
inline
void dispatch_reduction_strides(
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::index_sequence<Is...> input_indices,
	Indexing indexing,
	const Callable &callable
)
{
	dispatch_inner_loop_strides(
		[&] (auto kept_strides)
		{
			dispatch_inner_loop_strides(
				[&] (auto reduced_strides)
				{
					dispatch_index_run(
						[&] (auto index_run)
						{
							callable(kept_strides, reduced_strides, index_run);
						},
						reduced_layout,
						sizeof...(Is),
						indexing
					);
				},
				reduced_layout,
				input_indices
			);
		},
		kept_layout,
		input_indices
	);
}

/**
 * @brief Fold a reduction by splitting the space it folds over.
 *
 * Each chunk folds its own slice of the reduced space over the whole surviving
 * space into partials of its own, and the thread that joins them merges those
 * and finalizes once. The kernel's merge is what makes this expressible, and
 * this is the only caller of it.
 *
 * @warning Splitting the fold reassociates it, so a sum of floating point
 * values stops being bit for bit what one thread computes, and stops being the
 * same across worker counts.
 */
template <
	typename Kernel,
	typename Outputs,
	typename Inputs,
	typename KeptStrides,
	typename ReducedStrides,
	typename IndexRun
>
inline
void run_reduction_fold_split(
	const Kernel &kernel,
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::size_t reduction_count,
	const Outputs &outputs,
	const Inputs &inputs,
	const KeptStrides &kept_strides,
	const ReducedStrides &reduced_strides,
	const IndexRun &index_run,
	std::size_t kept_count,
	std::size_t chunk_count,
	const loop_schedule &schedule
)
{
	const auto make_runner = [&]
	{
		return make_reduction_runner(
			kernel,
			kept_layout,
			reduced_layout,
			reduction_count,
			outputs,
			inputs,
			kept_strides,
			reduced_strides,
			index_run
		);
	};

	typename decltype(make_runner())::partial_buffers buffers;
	allocate_accumulator_buffers(buffers, chunk_count*kept_count);

	// Cut here rather than letting the pool cut, so that a chunk index names
	// the same slice however many chunks the pool runs at once, and so that
	// this still works when it declines to split at all.
	schedule.with_grain(1).run(
		chunk_count,
		[&] (std::size_t first, std::size_t last)
		{
			for (std::size_t chunk = first; chunk < last; ++chunk)
			{
				std::size_t begin = 0;
				std::size_t end = 0;
				compute_chunk_range(
					reduction_count,
					chunk_count,
					chunk,
					begin,
					end
				);

				make_runner().fold_slice_into(
					chunk,
					kept_count,
					begin,
					end,
					buffers
				);
			}
		}
	);

	make_runner().merge_partials(chunk_count, kept_count, buffers);
}

/**
 * @brief Fold a reduction by splitting the space that survives it.
 *
 * Each chunk fills outputs of its own, folded start to finish in the order one
 * thread would fold them, so nothing has to be merged and the answer is
 * unchanged down to the last bit.
 */
template <
	typename Kernel,
	typename Outputs,
	typename Inputs,
	typename Indexing,
	std::size_t... Is
>
inline
void run_reduction_output_split(
	const Kernel &kernel,
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::size_t reduction_count,
	const Outputs &outputs,
	const Inputs &inputs,
	Indexing indexing,
	std::size_t kept_count,
	const loop_schedule &schedule,
	std::index_sequence<Is...> input_indices
)
{
	// One iteration of the surviving space folds the whole reduced space, so
	// that is what an iteration costs and what the grain is stated in.
	const auto cost = std::max<std::size_t>(reduction_count, 1);

	// The split is outside the stride dispatch. Inside, the body handed to the
	// pool would be a distinct type per pair of stride combinations and would
	// instantiate the type erasure 3^(2N) times over.
	schedule.with_grain(grain_for_cost(cost)).run(
		kept_count,
		[&] (std::size_t begin, std::size_t end)
		{
			dispatch_reduction_strides(
				kept_layout,
				reduced_layout,
				input_indices,
				indexing,
				[&] (auto kept_strides, auto reduced_strides, auto index_run)
				{
					// A runner of its own per chunk, so that the cursors and
					// the accumulators it carries live on the stack of
					// whichever thread runs it.
					make_reduction_runner(
						kernel,
						kept_layout,
						reduced_layout,
						reduction_count,
						outputs,
						inputs,
						kept_strides,
						reduced_strides,
						index_run
					).reduce_range(begin, end);
				}
			);
		}
	);
}

} // namespace detail

template <typename Kernel, typename... Outs, typename... Ins>
inline
void run_reduction_vector_loop(
	const Kernel &kernel,
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::size_t reduction_count,
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs
)
{
	run_reduction_vector_loop(
		kernel,
		kept_layout,
		reduced_layout,
		reduction_count,
		outputs,
		inputs,
		loop_schedule()
	);
}

template <typename Kernel, typename... Outs, typename... Ins>
inline
void run_reduction_vector_loop(
	const Kernel &kernel,
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::size_t reduction_count,
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	const loop_schedule &schedule
)
{
	run_indexed_reduction_vector_loop(
		kernel,
		kept_layout,
		reduced_layout,
		reduction_count,
		outputs,
		inputs,
		no_index_tag(),
		schedule
	);
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename Indexing
>
inline
void run_indexed_reduction_vector_loop(
	const Kernel &kernel,
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::size_t reduction_count,
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	Indexing indexing
)
{
	run_indexed_reduction_vector_loop(
		kernel,
		kept_layout,
		reduced_layout,
		reduction_count,
		outputs,
		inputs,
		indexing,
		loop_schedule()
	);
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename Indexing
>
inline
void run_indexed_reduction_vector_loop(
	const Kernel &kernel,
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::size_t reduction_count,
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	Indexing indexing,
	const loop_schedule &schedule
)
{
	REXLIB_CONST_CONSTEXPR std::index_sequence_for<Ins...> input_indices {};

	const auto kept_count = kept_layout.compute_element_count();
	const auto workers = schedule.get_concurrency();

	const auto chunk_count =
		should_split_inner_space(kept_count, reduction_count, workers)
			? count_inner_chunks(kept_count, reduction_count, workers)
			: 1;
	if (chunk_count < 2)
	{
		detail::run_reduction_output_split(
			kernel,
			kept_layout,
			reduced_layout,
			reduction_count,
			outputs,
			inputs,
			indexing,
			kept_count,
			schedule,
			input_indices
		);

		return;
	}

	detail::dispatch_reduction_strides(
		kept_layout,
		reduced_layout,
		input_indices,
		indexing,
		[&] (auto kept_strides, auto reduced_strides, auto index_run)
		{
			detail::run_reduction_fold_split(
				kernel,
				kept_layout,
				reduced_layout,
				reduction_count,
				outputs,
				inputs,
				kept_strides,
				reduced_strides,
				index_run,
				kept_count,
				chunk_count,
				schedule
			);
		}
	);
}

template <typename Kernel, typename... Outs, typename... Ins>
inline
void run_reduction_loop(
	const Kernel &kernel,
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::size_t reduction_count,
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs
)
{
	run_reduction_loop(
		kernel,
		kept_layout,
		reduced_layout,
		reduction_count,
		outputs,
		inputs,
		loop_schedule()
	);
}

template <typename Kernel, typename... Outs, typename... Ins>
inline
void run_reduction_loop(
	const Kernel &kernel,
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::size_t reduction_count,
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	const loop_schedule &schedule
)
{
	run_indexed_reduction_loop(
		kernel,
		kept_layout,
		reduced_layout,
		reduction_count,
		outputs,
		inputs,
		no_index_tag(),
		schedule
	);
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename Indexing
>
inline
void run_indexed_reduction_loop(
	const Kernel &kernel,
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::size_t reduction_count,
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	Indexing indexing
)
{
	run_indexed_reduction_loop(
		kernel,
		kept_layout,
		reduced_layout,
		reduction_count,
		outputs,
		inputs,
		indexing,
		loop_schedule()
	);
}

template <
	typename Kernel,
	typename... Outs,
	typename... Ins,
	typename Indexing
>
inline
void run_indexed_reduction_loop(
	const Kernel &kernel,
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::size_t reduction_count,
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	Indexing indexing,
	const loop_schedule &schedule
)
{
	run_indexed_reduction_vector_loop(
		make_reduction_element_adaptor(kernel),
		kept_layout,
		reduced_layout,
		reduction_count,
		outputs,
		inputs,
		indexing,
		schedule
	);
}

} // namespace cpu
} // namespace rexlib
