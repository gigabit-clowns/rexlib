// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_functor.hpp"

#include "slice_matching_operand_cores.hpp"

#include <backends/cpu/em/skeletons/central_slice/shell_weights.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_task.hpp>
#include <backends/cpu/loops/claimed_loop.hpp>

#include <core/layout/operand_core.hpp>

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/span.hpp>

#include <algorithm>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cpu
{

template <typename T, typename Transfer, typename Statistic>
inline
slice_matching_functor<T, Transfer, Statistic>::slice_matching_functor(
	slice_matching_layout_plan plan,
	operand_descriptor volume,
	std::shared_ptr<prepared_slice_volumes<T>> volumes,
	const em::gridding_window &window,
	const parameters_type &parameters,
	const slice_matching_tuning &tuning
)
	: m_plan(std::move(plan))
	, m_volume(std::move(volume))
	, m_volumes(std::move(volumes))
	, m_extractor(
		window,
		operand_core(
			2,
			{{
				m_plan.get_slice_extent(),
				m_plan.get_slice_extent() / 2 + 1,
				1
			}},
			{{
				static_cast<std::ptrdiff_t>(m_plan.get_slice_extent() / 2 + 1),
				1,
				0
			}}
		),
		get_input_core(m_plan, Statistic::volume_index),
		get_input_core(m_plan, Statistic::transform_index)
	)
	, m_parameters(parameters)
	, m_tuning(tuning)
{
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Outs, typename... Ins>
inline
void slice_matching_functor<T, Transfer, Statistic>::operator()(
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	std::tuple<>,
	span<const content_stamp> input_stamps,
	thread_pool &pool
) const
{
	using task_type = slice_matching_task<T, Transfer, Statistic>;

	const slice_disc disc(
		m_plan.get_slice_extent(),
		find_widest_shell(std::get<Statistic::radial_index>(inputs))
	);
	const loop_schedule schedule(pool, 1);
	const auto table = make_transfer_table(
		inputs,
		disc,
		schedule,
		typename Transfer::has_input_type()
	);

	const auto kept_count =
		m_plan.get_kept_slice_layout().compute_element_count();
	if (kept_count == 0)
	{
		return;
	}

	prepared_slice_volumes_source source{ m_volume, m_extractor.get_guard() };
	source.volume.set_content_stamp(input_stamps[Statistic::volume_index]);
	const auto volumes = m_volumes->read(
		source, std::get<Statistic::volume_index>(inputs), schedule
	);

	const auto thread_count = schedule.get_concurrency();
	if (spreads_inside(kept_count, thread_count))
	{
		task_type task(
			m_plan, m_extractor, *volumes, disc, table, m_tuning, schedule
		);
		for (std::size_t kept_slice = 0; kept_slice < kept_count; ++kept_slice)
		{
			task.run(kept_slice, outputs, inputs);
		}
		return;
	}

	std::vector<task_type> tasks;
	tasks.reserve(thread_count);
	for (std::size_t thread = 0; thread < thread_count; ++thread)
	{
		tasks.emplace_back(
			m_plan,
			m_extractor,
			*volumes,
			disc,
			table,
			m_tuning,
			schedule.serial()
		);
	}
	run_claimed_loop(
		schedule,
		kept_count,
		make_span(tasks),
		[&] (task_type &task, std::size_t kept_slice)
		{
			task.run(kept_slice, outputs, inputs);
		}
	);
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
typename slice_matching_functor<T, Transfer, Statistic>::table_type
slice_matching_functor<T, Transfer, Statistic>::make_transfer_table(
	const std::tuple<const Ins*...> &inputs,
	const slice_disc &disc,
	const loop_schedule &schedule,
	std::true_type /*has_input*/
) const
{
	return Transfer::make_table(
		m_parameters,
		get_input_core(m_plan, Statistic::transfer_index),
		m_plan.get_input_layout(Statistic::transfer_index),
		std::get<Statistic::transfer_index>(inputs),
		disc,
		m_tuning,
		schedule
	);
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
typename slice_matching_functor<T, Transfer, Statistic>::table_type
slice_matching_functor<T, Transfer, Statistic>::make_transfer_table(
	const std::tuple<const Ins*...>& /*inputs*/,
	const slice_disc &disc,
	const loop_schedule &schedule,
	std::false_type /*has_input*/
) const
{
	return Transfer::template make_table<T>(
		m_parameters,
		disc,
		m_tuning,
		schedule
	);
}

template <typename T, typename Transfer, typename Statistic>
inline
bool slice_matching_functor<T, Transfer, Statistic>::spreads_inside(
	std::size_t kept_count,
	std::size_t thread_count
) const noexcept
{
	if (kept_count == 1)
	{
		return true;
	}

	const auto image_count = m_plan.reduces_images()
		? 1
		: m_plan.get_image_layout().compute_element_count();
	const auto spread_count = std::max(
		image_count,
		m_plan.get_reduced_slice_layout().compute_element_count()
	);
	return kept_count < thread_count && spread_count > kept_count;
}

template <typename T, typename Transfer, typename Statistic>
inline
std::ptrdiff_t
slice_matching_functor<T, Transfer, Statistic>::find_widest_shell(
	const T *radial
) const
{
	const auto &layout = m_plan.get_input_layout(Statistic::radial_index);
	const auto core = get_input_core(m_plan, Statistic::radial_index);
	const auto count = layout.compute_element_count();
	std::ptrdiff_t widest = -1;
	joint_cursor cursor;
	for (std::size_t element = 0; element < count; ++element)
	{
		layout.seek(cursor, element);
		widest = std::max(
			widest,
			find_last_shell(
				radial + cursor.get_offsets()[0],
				core.get_stride(0),
				core.get_extent(0)
			)
		);
	}
	return widest;
}

} // namespace cpu
} // namespace rexlib
