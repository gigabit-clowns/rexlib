// SPDX-License-Identifier: GPL-3.0-only

#include "elementwise_loop.hpp"

#include "elementwise_element_adaptor.hpp"
#include <backends/cpu/loops/indices/element_index.hpp>
#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>
#include "layout_run_walk.hpp"
#include "loop_schedule.hpp"

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <functional>
#include <tuple>
#include <utility>
#include <type_traits>

namespace rexlib
{
namespace cpu
{
namespace detail
{

template <typename InnerLoop, typename... Pointers, std::size_t... Is>
inline
void run_elementwise_outer_loop_impl(
	const InnerLoop &inner_loop,
	const joint_layout &layout,
	std::size_t begin,
	std::size_t end,
	const std::tuple<Pointers...> &pointers,
	std::index_sequence<Is...>
)
{
	joint_cursor ite;
	walk_layout_runs(
		layout,
		ite,
		begin,
		end,
		[&] (std::size_t, std::size_t count)
		{
			const auto offsets = ite.get_offsets();
			inner_loop(ite, count, std::get<Is>(pointers) + offsets[Is]...);
		}
	);
}

/**
 * @brief Walk one chunk of a layout's iteration space at vector granularity.
 *
 * The kernel is invoked as `kernel(pointers, strides, count, index_run)`,
 * the index run being handed over even when it is @ref no_index_tag.
 */
template <typename Kernel, typename Indexing, typename... Pointers>
inline
void run_indexed_vector_chunk(
	const Kernel &kernel,
	const joint_layout &layout,
	Indexing indexing,
	std::size_t begin,
	std::size_t end,
	Pointers... pointers
)
{
	dispatch_inner_loop_strides(
		[&] (auto strides)
		{
			dispatch_index_run(
				[&] (auto index_run)
				{
					run_elementwise_outer_loop_impl(
						[&] (
							const joint_cursor &cursor,
							std::size_t count,
							Pointers... vector_pointers
						)
						{
							kernel(
								std::make_tuple(vector_pointers...),
								strides,
								count,
								rebase_index_run(
									index_run,
									cursor.get_offsets().data() +
									sizeof...(Pointers)
								)
							);
						},
						layout,
						begin,
						end,
						std::make_tuple(pointers...),
						std::index_sequence_for<Pointers...>()
					);
				},
				layout,
				sizeof...(Pointers),
				indexing
			);
		},
		layout,
		std::integral_constant<std::size_t, sizeof...(Pointers)>()
	);
}

template <typename Kernel, typename Indexing, typename... Pointers>
inline
void run_indexed_vector_loop_impl(
	const Kernel &kernel,
	const joint_layout &layout,
	Indexing indexing,
	const loop_schedule &schedule,
	Pointers... pointers
)
{
	// The split goes outside the stride dispatch, not inside it. Inside, the
	// body handed to the schedule would be a distinct type per stride
	// combination and would instantiate the whole of the pool's type erasure
	// 3^N times over; outside, it is instantiated once. The cost is resolving
	// the strides once per chunk rather than once per loop, which is a switch
	// over one stride per operand against a chunk of at least one grain.
	schedule.run(
		layout.compute_element_count(),
		[&kernel, &layout, indexing, &pointers...]
		(std::size_t begin, std::size_t end)
		{
			run_indexed_vector_chunk(
				kernel,
				layout,
				indexing,
				begin,
				end,
				pointers...
			);
		}
	);
}

} // namespace detail

template <typename InnerLoop, typename... Pointers>
inline
void run_elementwise_outer_loop(
	InnerLoop &&inner_loop,
	const joint_layout &layout,
	Pointers... pointers
)
{
	run_elementwise_outer_loop_range(
		std::forward<InnerLoop>(inner_loop),
		layout,
		0,
		layout.compute_element_count(),
		pointers...
	);
}

template <typename InnerLoop, typename... Pointers>
inline
void run_elementwise_outer_loop_range(
	const InnerLoop &inner_loop,
	const joint_layout &layout,
	std::size_t begin,
	std::size_t end,
	Pointers... pointers
)
{
	detail::run_elementwise_outer_loop_impl(
		[&inner_loop] (
			const joint_cursor& /*cursor*/,
			std::size_t count,
			Pointers... vector_pointers
		)
		{
			inner_loop(vector_pointers..., count);
		},
		layout,
		begin,
		end,
		std::make_tuple(pointers...),
		std::make_index_sequence<sizeof...(Pointers)>()
	);
}

template <typename Kernel, typename... Pointers>
inline
void run_elementwise_vector_loop(
	const Kernel &kernel,
	const joint_layout &layout,
	Pointers... pointers
)
{
	run_elementwise_vector_loop(kernel, layout, loop_schedule(), pointers...);
}

template <typename Kernel, typename... Pointers>
inline
void run_elementwise_vector_loop(
	const Kernel &kernel,
	const joint_layout &layout,
	const loop_schedule &schedule,
	Pointers... pointers
)
{
	run_indexed_elementwise_vector_loop(
		kernel,
		layout,
		no_index_tag(),
		schedule,
		pointers...
	);
}

template <typename Kernel, typename Indexing, typename... Pointers>
inline
void run_indexed_elementwise_vector_loop(
	const Kernel &kernel,
	const joint_layout &layout,
	Indexing indexing,
	Pointers... pointers
)
{
	run_indexed_elementwise_vector_loop(
		kernel,
		layout,
		indexing,
		loop_schedule(),
		pointers...
	);
}

template <typename Kernel, typename Indexing, typename... Pointers>
inline
void run_indexed_elementwise_vector_loop(
	const Kernel &kernel,
	const joint_layout &layout,
	Indexing indexing,
	const loop_schedule &schedule,
	Pointers... pointers
)
{
	detail::run_indexed_vector_loop_impl(
		[&kernel] (
			const auto &vector_pointers,
			const auto &strides,
			std::size_t count,
			const auto &index_run
		)
		{
			invoke_with_index(
				kernel,
				index_run,
				vector_pointers,
				strides,
				count
			);
		},
		layout,
		indexing,
		schedule,
		pointers...
	);
}

template <typename Op, typename... Pointers>
inline
void run_elementwise_loop(
	const Op &op,
	const joint_layout &layout,
	Pointers... pointers
)
{
	run_elementwise_loop(op, layout, loop_schedule(), pointers...);
}

template <typename Op, typename... Pointers>
inline
void run_elementwise_loop(
	const Op &op,
	const joint_layout &layout,
	const loop_schedule &schedule,
	Pointers... pointers
)
{
	run_indexed_elementwise_loop(
		op,
		layout,
		no_index_tag(),
		schedule,
		pointers...
	);
}

template <typename Op, typename Indexing, typename... Pointers>
inline
void run_indexed_elementwise_loop(
	const Op &op,
	const joint_layout &layout,
	Indexing indexing,
	Pointers... pointers
)
{
	run_indexed_elementwise_loop(
		op,
		layout,
		indexing,
		loop_schedule(),
		pointers...
	);
}

template <typename Op, typename Indexing, typename... Pointers>
inline
void run_indexed_elementwise_loop(
	const Op &op,
	const joint_layout &layout,
	Indexing indexing,
	const loop_schedule &schedule,
	Pointers... pointers
)
{
	run_indexed_elementwise_vector_loop(
		make_elementwise_element_adaptor(std::cref(op)),
		layout,
		indexing,
		schedule,
		pointers...
	);
}

} // namespace cpu
} // namespace rexlib
