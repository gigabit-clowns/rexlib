// SPDX-License-Identifier: GPL-3.0-only

#include "slice_insertion_functor.hpp"

#include <backends/cpu/em/skeletons/central_slice/alternating_sign.hpp>
#include "row_insertion_kernel.hpp"
#include <backends/cpu/em/skeletons/central_slice/tabulated_phase.hpp>
#include "make_slice_state.hpp"
#include "summed_slice_weight.hpp"
#include "tile_insertion_kernel.hpp"

#include <backends/cpu/skeletons/fourier/axis_phase.hpp>
#include <backends/cpu/em/parameters/gridding_window/visit_gridding_window.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/shell_weights.hpp>
#include <backends/cpu/em/skeletons/central_slice/tile_claim_order.hpp>
#include <backends/cpu/loops/claimed_loop.hpp>
#include <backends/cpu/loops/parallel_grain.hpp>
#include <backends/cpu/em/skeletons/central_slice/volume_tiling.hpp>

#include <rexlib/backends/cpu/hardware/parallel_for.hpp>
#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename T, typename SampleWeight>
inline
slice_insertion_functor<T, SampleWeight>::slice_insertion_functor(
	slice_insertion_layout_plan plan,
	const em::gridding_window &window,
	const parameters_type &parameters,
	const slice_insertion_tuning &tuning
)
	: m_plan(std::move(plan))
	, m_window(window)
	, m_parameters(parameters)
	, m_tuning(tuning)
{
}

template <typename T, typename SampleWeight>
template <typename... Outs, typename... Ins>
inline
void slice_insertion_functor<T, SampleWeight>::operator()(
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	std::tuple<>,
	thread_pool &pool
) const
{
	visit_gridding_window<T>(
		m_window,
		[this, &outputs, &inputs, &pool] (const auto &window)
		{
			this->run_with_window(window, outputs, inputs, pool);
		}
	);
}

template <typename T, typename SampleWeight>
template <typename Window, typename... Outs, typename... Ins>
inline
void slice_insertion_functor<T, SampleWeight>::run_with_window(
	const Window &window,
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	thread_pool &pool
) const
{
	auto *numerator = std::get<0>(outputs);
	auto *denominator = std::get<1>(outputs);
	const auto extent = m_plan.get_volume_extent();
	if (extent % 2 == 0)
	{
		run(
			window,
			alternating_sign<T>(),
			numerator,
			denominator,
			inputs,
			pool
		);
	}
	else
	{
		run(
			window,
			tabulated_phase<T>(extent),
			numerator,
			denominator,
			inputs,
			pool
		);
	}
}

template <typename T, typename SampleWeight>
template <typename Window, typename VolumePhase, typename... Ins>
inline
void slice_insertion_functor<T, SampleWeight>::run(
	const Window &window,
	const VolumePhase &phase,
	complex_type *numerator,
	T *denominator,
	const std::tuple<const Ins*...> &inputs,
	thread_pool &pool
) const
{
	const auto extent = m_plan.get_volume_extent();
	const auto half_extent = extent / 2 + 1;
	const auto row_bytes = half_extent * (sizeof(complex_type) + sizeof(T));
	const volume_tiling tiling(
		extent,
		choose_tile_extent(
			extent,
			row_bytes,
			m_tuning.get_tile_byte_budget(),
			m_tuning.get_tiles_per_thread() * pool.get_size(),
			m_window.get_half_width()
		)
	);

	if (m_plan.get_image_count() * m_plan.get_shift_count() == 1)
	{
		run_direct(
			window, phase, tiling, numerator, denominator, inputs, pool
		);
	}
	else
	{
		run_summed(
			window, phase, tiling, numerator, denominator, inputs, pool
		);
	}
}

template <typename T, typename SampleWeight>
template <typename Window, typename VolumePhase, typename... Ins>
inline
void slice_insertion_functor<T, SampleWeight>::run_direct(
	const Window &window,
	const VolumePhase &phase,
	const volume_tiling &tiling,
	complex_type *numerator,
	T *denominator,
	const std::tuple<const Ins*...> &inputs,
	thread_pool &pool
) const
{
	std::vector<slice_entry> entries;
	std::vector<slice_state_type> states;
	std::vector<complex_type> phases;
	settle_slices(inputs, entries, states, phases, pool);

	const auto tile_count = tiling.get_tile_count();
	const tile_claim_order order(
		make_span(entries),
		m_plan.get_kept_count(),
		tiling,
		m_plan.get_volume_extent()
	);
	run_claimed_loop(
		loop_schedule(pool, 1),
		order.get_task_count(),
		[&](std::size_t position)
		{
			const auto task = order.get_task(position);
			insert_tile(
				window,
				phase,
				numerator,
				denominator,
				inputs,
				entries,
				states,
				phases,
				task / tile_count,
				tiling.get_tile(task % tile_count)
			);
		}
	);
}

template <typename T, typename SampleWeight>
template <typename Window, typename VolumePhase, typename... Ins>
inline
void slice_insertion_functor<T, SampleWeight>::run_summed(
	const Window &window,
	const VolumePhase &phase,
	const volume_tiling &tiling,
	complex_type *numerator,
	T *denominator,
	const std::tuple<const Ins*...> &inputs,
	thread_pool &pool
) const
{
	using summer_type = slice_image_summer<T, SampleWeight>;

	const auto n = m_plan.get_slice_extent();
	const auto h = n / 2 + 1;
	const auto kept_count = m_plan.get_kept_count();
	const auto slice_count = m_plan.get_slice_count();
	const auto sum_bytes = n * h * (sizeof(complex_type) + sizeof(T)) +
		h * sizeof(T) + (h + n) * sizeof(complex_type);
	const auto run_size = std::max<std::size_t>(
		1,
		std::min(
			slice_count,
			m_tuning.get_sum_byte_budget() /
				(std::max<std::size_t>(1, kept_count) * sum_bytes)
		)
	);
	const auto run_count =
		std::max<std::size_t>(1, (slice_count + run_size - 1) / run_size);

	summed_slice_run<T> sums(n, kept_count * run_size);
	const loop_schedule schedule(pool, 1);
	std::vector<summer_type> summers(
		schedule.get_concurrency(),
		summer_type(m_plan, m_parameters)
	);

	const auto tile_count = tiling.get_tile_count();
	for (std::size_t run = 0; run < run_count; ++run)
	{
		const auto begin = run * run_size;
		const auto count = std::min(run_size, slice_count - begin);
		const auto entry_count = kept_count * count;
		const auto part_count =
			count_row_parts(entry_count, schedule.get_concurrency());
		if (part_count > 1)
		{
			for (std::size_t index = 0; index < entry_count; ++index)
			{
				sum_slice(
					inputs,
					index / count,
					begin + index % count,
					schedule,
					make_span(summers.data(), part_count),
					sums,
					index
				);
			}
		}
		else
		{
			run_claimed_loop(
				schedule,
				entry_count,
				make_span(summers),
				[&](summer_type &summer, std::size_t index)
				{
					sum_slice(
						inputs,
						index / count,
						begin + index % count,
						schedule.serial(),
						make_span(&summer, 1),
						sums,
						index
					);
				}
			);
		}

		const tile_claim_order order(
			sums.get_entries(entry_count),
			kept_count,
			tiling,
			m_plan.get_volume_extent()
		);
		const bool is_first = run == 0;
		run_claimed_loop(
			schedule,
			order.get_task_count(),
			[&](std::size_t position)
			{
				const auto task = order.get_task(position);
				insert_summed_tile(
					window,
					phase,
					numerator,
					denominator,
					inputs,
					sums,
					count,
					task / tile_count,
					tiling.get_tile(task % tile_count),
					is_first
				);
			}
		);
	}
}

template <typename T, typename SampleWeight>
template <typename... Ins>
inline
void slice_insertion_functor<T, SampleWeight>::settle_slices(
	const std::tuple<const Ins*...> &inputs,
	std::vector<slice_entry> &entries,
	std::vector<slice_state_type> &states,
	std::vector<complex_type> &phases,
	thread_pool &pool
) const
{
	const auto n = m_plan.get_slice_extent();
	const auto h = n / 2 + 1;
	const auto table_size = h + n;
	const auto input_count = sizeof...(Ins);
	const auto slice_count = m_plan.get_slice_count();
	const auto count = m_plan.get_kept_count() * slice_count;

	entries.resize(count);
	states.resize(count);
	phases.resize(count * table_size);

	const auto &kept_layout = m_plan.get_kept_layout();
	const auto &slice_layout = m_plan.get_slice_layout();
	const auto radial_stride =
		m_plan.get_input_core(SampleWeight::radial_index).get_stride(0);
	const auto shift_stride =
		m_plan.get_input_core(SampleWeight::shift_index).get_stride(0);
	const auto *transforms = std::get<SampleWeight::transform_index>(inputs);
	const auto *shifts = std::get<SampleWeight::shift_index>(inputs);
	const auto *weights = std::get<SampleWeight::weight_index>(inputs);
	const auto *radials = std::get<SampleWeight::radial_index>(inputs);

	parallel_for(
		pool,
		count,
		16,
		[&](std::size_t begin, std::size_t end)
		{
			joint_cursor kept_cursor;
			joint_cursor slice_cursor;
			std::vector<std::ptrdiff_t> offsets(input_count);
			for (auto index = begin; index < end; ++index)
			{
				kept_layout.seek(kept_cursor, index / slice_count);
				slice_layout.seek(slice_cursor, index % slice_count);
				const auto kept_offsets = kept_cursor.get_offsets();
				const auto slice_offsets = slice_cursor.get_offsets();
				for (std::size_t input = 0; input < input_count; ++input)
				{
					offsets[input] =
						kept_offsets[input] + slice_offsets[input];
				}

				const auto weight = static_cast<double>(
					weights[offsets[SampleWeight::weight_index]]
				);
				if (weight == 0.0)
				{
					entries[index] = slice_entry();
					continue;
				}

				const auto *transform =
					transforms + offsets[SampleWeight::transform_index];
				const auto *shift =
					shifts + offsets[SampleWeight::shift_index];
				const auto radial_offset =
					offsets[SampleWeight::radial_index];
				const auto phase_offset = index * table_size;
				fill_phases(
					transform,
					static_cast<double>(shift[0]),
					static_cast<double>(shift[shift_stride]),
					&phases[phase_offset]
				);
				entries[index] = slice_entry(
					make_frame(transform),
					find_last_shell(
						radials + radial_offset, radial_stride, h
					),
					weight,
					offsets[2],
					radial_offset,
					phase_offset
				);
				states[index] = make_slice_state<T, SampleWeight>(
					m_parameters,
					m_plan,
					inputs,
					make_span(offsets)
				);
			}
		}
	);
}

template <typename T, typename SampleWeight>
inline
std::size_t slice_insertion_functor<T, SampleWeight>::count_row_parts(
	std::size_t entry_count,
	std::size_t thread_count
) const noexcept
{
	const auto row_count = m_plan.get_slice_extent();
	const auto row_cost =
		m_plan.get_image_count() * m_plan.get_shift_count() *
		(row_count / 2 + 1);
	const auto part_count = std::max<std::size_t>(
		1,
		std::min(thread_count, row_count / grain_for_cost(row_cost))
	);

	// The rows are spread when the slices would occupy a quarter of the
	// threads at most.
	return 4 * entry_count <= part_count ? part_count : 1;
}

template <typename T, typename SampleWeight>
template <typename... Ins>
inline
void slice_insertion_functor<T, SampleWeight>::sum_slice(
	const std::tuple<const Ins*...> &inputs,
	std::size_t kept,
	std::size_t slice,
	const loop_schedule &schedule,
	span<slice_image_summer<T, SampleWeight>> summers,
	summed_slice_run<T> &sums,
	std::size_t index
) const
{
	using summer_type = slice_image_summer<T, SampleWeight>;

	const auto input_count = sizeof...(Ins);
	joint_cursor kept_cursor;
	joint_cursor slice_cursor;
	m_plan.get_kept_layout().seek(kept_cursor, kept);
	m_plan.get_slice_layout().seek(slice_cursor, slice);
	const auto kept_offsets = kept_cursor.get_offsets();
	const auto slice_offsets = slice_cursor.get_offsets();
	std::vector<std::ptrdiff_t> offsets(input_count);
	for (std::size_t input = 0; input < input_count; ++input)
	{
		offsets[input] = kept_offsets[input] + slice_offsets[input];
	}

	auto &sum = sums.get_sum(index);
	summers[0].start(make_span(offsets), inputs, sum);

	const auto row_count = m_plan.get_slice_extent();
	const auto part_count = summers.size();
	run_claimed_loop(
		schedule,
		part_count,
		summers,
		[&](summer_type &summer, std::size_t part)
		{
			summer.add_rows(
				make_span(offsets),
				inputs,
				part * row_count / part_count,
				(part + 1) * row_count / part_count,
				sum
			);
		}
	);

	const auto *transform =
		std::get<SampleWeight::transform_index>(inputs) +
		offsets[SampleWeight::transform_index];
	fill_phases(transform, 0.0, 0.0, sums.get_phases(index));
	sums.set_entry(
		index,
		slice_entry(make_frame(transform), sum.get_last_shell(), 1.0, 0, 0, 0)
	);
}

template <typename T, typename SampleWeight>
template <typename U>
inline
double slice_insertion_functor<T, SampleWeight>::read_transform(
	const U *transform,
	std::size_t row,
	std::size_t column
) const noexcept
{
	const auto &core = m_plan.get_input_core(SampleWeight::transform_index);
	return static_cast<double>(transform[
		static_cast<std::ptrdiff_t>(row) * core.get_stride(0) +
		static_cast<std::ptrdiff_t>(column) * core.get_stride(1)
	]);
}

template <typename T, typename SampleWeight>
template <typename U>
inline
slice_frame slice_insertion_functor<T, SampleWeight>::make_frame(
	const U *transform
) const noexcept
{
	const auto scale = static_cast<double>(m_plan.get_volume_extent()) /
		static_cast<double>(m_plan.get_slice_extent());
	return slice_frame(
		{{
			read_transform(transform, 0, 0),
			read_transform(transform, 0, 1),
			read_transform(transform, 0, 2)
		}},
		{{
			read_transform(transform, 1, 0),
			read_transform(transform, 1, 1),
			read_transform(transform, 1, 2)
		}},
		scale
	);
}

template <typename T, typename SampleWeight>
template <typename U>
inline
void slice_insertion_functor<T, SampleWeight>::fill_phases(
	const U *transform,
	double shift_x,
	double shift_y,
	complex_type *phases
) const
{
	const auto n = m_plan.get_slice_extent();
	const auto h = n / 2 + 1;
	const auto half = n / 2;
	const auto centre = static_cast<double>(half);
	fill_axis_phase(
		phases, h, n, centre + read_transform(transform, 0, 3) + shift_x
	);
	fill_axis_phase(
		phases + h, n, n, centre + read_transform(transform, 1, 3) + shift_y
	);
}

template <typename T, typename SampleWeight>
template <typename Window, typename VolumePhase, typename... Ins>
inline
void slice_insertion_functor<T, SampleWeight>::insert_tile(
	const Window &window,
	const VolumePhase &phase,
	complex_type *numerator,
	T *denominator,
	const std::tuple<const Ins*...> &inputs,
	const std::vector<slice_entry> &entries,
	const std::vector<slice_state_type> &states,
	const std::vector<complex_type> &phases,
	std::size_t kept,
	const volume_tile &tile
) const
{
	const auto input_count = sizeof...(Ins);
	joint_cursor cursor;
	m_plan.get_kept_layout().seek(cursor, kept);
	const auto offsets = cursor.get_offsets();
	auto *numerator_tile = numerator + offsets[input_count];
	auto *denominator_tile = denominator + offsets[input_count + 1];
	copy_accumulators(
		numerator_tile, denominator_tile, inputs, offsets, tile
	);

	tile_insertion_kernel<T, Window, VolumePhase, SampleWeight> kernel(
		row_insertion_kernel<T, Window, VolumePhase, SampleWeight>(
			window,
			phase,
			m_plan.get_volume_extent(),
			m_plan.get_output_core(0),
			m_plan.get_output_core(1)
		),
		m_plan.get_slice_extent(),
		m_plan.get_input_core(2),
		m_plan.get_input_core(SampleWeight::radial_index)
	);
	kernel.set_tile(numerator_tile, denominator_tile, tile);

	const auto *slices = std::get<2>(inputs);
	const auto *radials = std::get<SampleWeight::radial_index>(inputs);
	const auto slice_count = m_plan.get_slice_count();
	for (std::size_t slice = 0; slice < slice_count; ++slice)
	{
		const auto index = kept * slice_count + slice;
		const auto &entry = entries[index];
		kernel.insert(
			entry,
			states[index],
			slices + entry.get_slice_offset(),
			radials + entry.get_radial_offset(),
			&phases[entry.get_phase_offset()]
		);
	}
}

template <typename T, typename SampleWeight>
template <typename Window, typename VolumePhase, typename... Ins>
inline
void slice_insertion_functor<T, SampleWeight>::insert_summed_tile(
	const Window &window,
	const VolumePhase &phase,
	complex_type *numerator,
	T *denominator,
	const std::tuple<const Ins*...> &inputs,
	const summed_slice_run<T> &sums,
	std::size_t slice_count,
	std::size_t kept,
	const volume_tile &tile,
	bool copies_accumulators
) const
{
	const auto input_count = sizeof...(Ins);
	joint_cursor cursor;
	m_plan.get_kept_layout().seek(cursor, kept);
	const auto offsets = cursor.get_offsets();
	auto *numerator_tile = numerator + offsets[input_count];
	auto *denominator_tile = denominator + offsets[input_count + 1];
	if (copies_accumulators)
	{
		copy_accumulators(
			numerator_tile, denominator_tile, inputs, offsets, tile
		);
	}

	const auto n = m_plan.get_slice_extent();
	const auto h = n / 2 + 1;
	const auto row_stride = static_cast<std::ptrdiff_t>(h);
	tile_insertion_kernel<T, Window, VolumePhase, summed_slice_weight> kernel(
		row_insertion_kernel<T, Window, VolumePhase, summed_slice_weight>(
			window,
			phase,
			m_plan.get_volume_extent(),
			m_plan.get_output_core(0),
			m_plan.get_output_core(1)
		),
		n,
		operand_core(2, {{ n, h, 0 }}, {{ row_stride, 1, 0 }}),
		operand_core(1, {{ h, 0, 0 }}, {{ 1, 0, 0 }})
	);
	kernel.set_tile(numerator_tile, denominator_tile, tile);

	for (std::size_t slice = 0; slice < slice_count; ++slice)
	{
		const auto index = kept * slice_count + slice;
		const auto &sum = sums.get_sum(index);
		kernel.insert(
			sums.get_entry(index),
			sums.get_state(index),
			sum.get_numerator(),
			sum.get_shells(),
			sums.get_phases(index)
		);
	}
}

template <typename T, typename SampleWeight>
template <typename... Ins>
inline
void slice_insertion_functor<T, SampleWeight>::copy_accumulators(
	complex_type *numerator_tile,
	T *denominator_tile,
	const std::tuple<const Ins*...> &inputs,
	span<const std::ptrdiff_t> offsets,
	const volume_tile &tile
) const noexcept
{
	const auto *numerator_accumulator = std::get<0>(inputs) + offsets[0];
	const auto *denominator_accumulator = std::get<1>(inputs) + offsets[1];
	if (
		!m_plan.output_matches_accumulator(0) ||
		numerator_tile != numerator_accumulator
	)
	{
		copy_tile(
			numerator_tile,
			m_plan.get_output_core(0),
			numerator_accumulator,
			m_plan.get_input_core(0),
			tile
		);
	}
	if (
		!m_plan.output_matches_accumulator(1) ||
		denominator_tile != denominator_accumulator
	)
	{
		copy_tile(
			denominator_tile,
			m_plan.get_output_core(1),
			denominator_accumulator,
			m_plan.get_input_core(1),
			tile
		);
	}
}

template <typename T, typename SampleWeight>
template <typename U>
inline
void slice_insertion_functor<T, SampleWeight>::copy_tile(
	U *output,
	const operand_core &output_core,
	const U *accumulator,
	const operand_core &accumulator_core,
	const volume_tile &tile
) const noexcept
{
	const auto width = static_cast<std::ptrdiff_t>(output_core.get_extent(2));
	for (auto z = tile.get_z_begin(); z < tile.get_z_end(); ++z)
	{
		for (auto y = tile.get_y_begin(); y < tile.get_y_end(); ++y)
		{
			const auto sz = static_cast<std::ptrdiff_t>(z);
			const auto sy = static_cast<std::ptrdiff_t>(y);
			auto *out = output +
				sz * output_core.get_stride(0) + sy * output_core.get_stride(1);
			const auto *in = accumulator +
				sz * accumulator_core.get_stride(0) +
				sy * accumulator_core.get_stride(1);
			const auto out_x = output_core.get_stride(2);
			const auto in_x = accumulator_core.get_stride(2);
			for (std::ptrdiff_t x = 0; x < width; ++x)
			{
				out[x * out_x] = in[x * in_x];
			}
		}
	}
}

} // namespace cpu
} // namespace rexlib
