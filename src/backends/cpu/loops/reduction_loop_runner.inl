// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_loop_runner.hpp"

#include "layout_run_walk.hpp"

#include <backends/cpu/loops/indices/element_index.hpp>
#include <backends/cpu/loops/strides/operand_pointers.hpp>

#include <rexlib/core/platform/assert.hpp>

#include <algorithm>

namespace rexlib
{
namespace cpu
{
namespace detail
{

/**
 * @brief Stride of an operand along the innermost axis of a layout.
 *
 * A layout of rank zero holds a single position and no stride to read, which
 * is the shape a reduction over every axis leaves behind.
 */
inline
std::ptrdiff_t get_inner_stride(
	const joint_layout &layout,
	std::size_t operand
)
{
	const auto strides = layout.get_strides(operand);
	return strides.empty() ? 0 : strides[0];
}

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::reduction_loop_runner(
	const Kernel &kernel,
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::size_t reduction_count,
	const output_pointers &outputs,
	const input_pointers &inputs,
	const kept_strides &kept_inner_strides,
	const reduced_strides &reduced_inner_strides,
	const IndexRun &index_run
)
	: m_kept_layout(kept_layout)
	, m_reduced_layout(reduced_layout)
	, m_reduction_count(reduction_count)
	, m_outputs(outputs)
	, m_inputs(inputs)
	, m_kept_strides(kept_inner_strides)
	, m_reduced_strides(reduced_inner_strides)
	, m_index_run(index_run)
	, m_output_strides(read_output_strides(kept_layout))
	, m_accumulators(
		kernel,
		kept_inner_strides,
		reduced_inner_strides,
		m_output_strides,
		reduction_count
	)
	, m_reduced_run(0)
{
}

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::reduce_range(std::size_t begin, std::size_t end)
{
	arm_reduced_space(0);

	for_each_strip(
		begin,
		end,
		[this] (
			const input_pointers &inputs,
			const output_pointers &outputs,
			std::size_t /*position*/,
			std::size_t width
		)
		{
			fold_whole_space(inputs, width);
			m_accumulators.finalize(outputs, width);
		}
	);
}

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::fold_slice_into(
	std::size_t chunk,
	std::size_t kept_count,
	std::size_t begin,
	std::size_t end,
	partial_buffers &buffers
)
{
	REXLIB_ASSERT( begin < end );
	arm_reduced_space(begin);

	const auto base = chunk*kept_count;
	for_each_strip(
		0,
		kept_count,
		[this, base, begin, end, &buffers] (
			const input_pointers &inputs,
			const output_pointers &/*outputs*/,
			std::size_t position,
			std::size_t width
		)
		{
			fold_slice(inputs, width, begin, end);
			m_accumulators.save(buffers, base + position, width);
		}
	);
}

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::merge_partials(
	std::size_t chunk_count,
	std::size_t kept_count,
	const partial_buffers &buffers
)
{
	for_each_strip(
		0,
		kept_count,
		[this, chunk_count, kept_count, &buffers] (
			const input_pointers &/*inputs*/,
			const output_pointers &outputs,
			std::size_t position,
			std::size_t width
		)
		{
			m_accumulators.merge_all(
				buffers,
				position,
				kept_count,
				chunk_count,
				width
			);
			m_accumulators.finalize(outputs, width);
		}
	);
}

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
auto reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::read_output_strides(
	const joint_layout &kept_layout
) -> output_stride_array
{
	output_stride_array result;
	for (std::size_t i = 0; i < result.size(); ++i)
	{
		result[i] = get_inner_stride(kept_layout, input_count + i);
	}
	return result;
}

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::arm_reduced_space(std::size_t begin)
{
	m_reduced_run = m_reduced_layout.seek(m_reduced_cursor, begin);
	m_reduced_origin = m_reduced_cursor;
}

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
template <typename Action>
inline
void reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::for_each_strip(
	std::size_t begin,
	std::size_t end,
	const Action &action
)
{
	walk_layout_runs(
		m_kept_layout,
		m_kept_cursor,
		begin,
		end,
		[this, &action] (std::size_t position, std::size_t count)
		{
			// The cursor may be parked inside a vector, in which case what
			// is left of it is what gets walked.
			for_each_strip_of_vector(position, count, action);
		}
	);
}

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
template <typename Action>
inline
void reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::for_each_strip_of_vector(
	std::size_t position,
	std::size_t vector_size,
	const Action &action
)
{
	const auto offsets = m_kept_cursor.get_offsets();
	const auto inputs = offset_pointers(
		m_inputs,
		offsets.data(),
		input_indices()
	);
	const auto outputs = offset_pointers(
		m_outputs,
		offsets.data() + input_count,
		output_indices()
	);

	for (std::size_t begin = 0; begin < vector_size; begin += strip_width)
	{
		const auto width = std::min(strip_width, vector_size - begin);

		action(
			step_pointers(inputs, begin, m_kept_strides, input_indices()),
			step_pointers(
				outputs,
				begin,
				m_output_strides,
				output_indices()
			),
			position + begin,
			width
		);
	}
}

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::fold_whole_space(const input_pointers &inputs, std::size_t width)
{
	if (m_reduced_run == 0)
	{
		m_accumulators.set_identity(width);
		return;
	}

	fold_slice(inputs, width, 0, m_reduction_count);
}

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::fold_slice(
	const input_pointers &inputs,
	std::size_t width,
	std::size_t begin,
	std::size_t end
)
{
	REXLIB_ASSERT( begin < end );

	m_reduced_cursor = m_reduced_origin;

	walk_placed_layout_runs(
		m_reduced_layout,
		m_reduced_cursor,
		m_reduced_run,
		end - begin,
		[this, &inputs, width] (std::size_t position, std::size_t count)
		{
			auto pointers = current_reduced_pointers(inputs);
			auto index_run = current_index_run();
			if (position == 0)
			{
				// The first element seeds the accumulators, and the rest
				// of its run is folded in behind it.
				m_accumulators.seed(pointers, width, index_run);
				pointers = step_pointers(
					pointers, 1, m_reduced_strides, input_indices()
				);
				index_run = advance_index_run(index_run, 1);
				--count;
			}

			fold_run(pointers, width, count, index_run);
		}
	);
}

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
void reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::fold_run(
	const input_pointers &base,
	std::size_t width,
	std::size_t count,
	const IndexRun &index_run
)
{
	const auto limit = accumulators_type::preferred_run_length(width);

	std::size_t done = 0;
	while (done < count)
	{
		const auto pass = std::min(limit, count - done);
		m_accumulators.combine(
			step_pointers(base, done, m_reduced_strides, input_indices()),
			width,
			pass,
			advance_index_run(index_run, done)
		);
		done += pass;
	}
}

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
auto reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::current_reduced_pointers(
	const input_pointers &inputs
) const -> input_pointers
{
	const auto offsets = m_reduced_cursor.get_offsets();
	return offset_pointers(inputs, offsets.data(), input_indices());
}

template <
	typename Kernel,
	typename IndexRun,
	typename... Outs,
	typename... Ins,
	typename... KeptStrides,
	typename... ReducedStrides
>
inline
IndexRun reduction_loop_runner<
	Kernel,
	IndexRun,
	std::tuple<Outs*...>,
	std::tuple<const Ins*...>,
	std::tuple<KeptStrides...>,
	std::tuple<ReducedStrides...>
>::current_index_run() const
{
	const auto offsets = m_reduced_cursor.get_offsets();
	return rebase_index_run(m_index_run, offsets.data() + input_count);
}

template <
	typename Kernel,
	typename IndexRun,
	typename Outputs,
	typename Inputs,
	typename KeptStrides,
	typename ReducedStrides
>
inline
reduction_loop_runner<
	Kernel,
	IndexRun,
	Outputs,
	Inputs,
	KeptStrides,
	ReducedStrides
>
make_reduction_runner(
	const Kernel &kernel,
	const joint_layout &kept_layout,
	const joint_layout &reduced_layout,
	std::size_t reduction_count,
	const Outputs &outputs,
	const Inputs &inputs,
	const KeptStrides &kept_strides,
	const ReducedStrides &reduced_strides,
	const IndexRun &index_run
)
{
	return {
		kernel,
		kept_layout,
		reduced_layout,
		reduction_count,
		outputs,
		inputs,
		kept_strides,
		reduced_strides,
		index_run
	};
}

} // namespace detail
} // namespace cpu
} // namespace rexlib
