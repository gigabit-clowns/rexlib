// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_functor.hpp"

#include <backends/cpu/em/skeletons/central_slice/shell_weights.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_task.hpp>
#include <backends/cpu/loops/claimed_loop.hpp>
#include <backends/cpu/loops/layouts/operand_core.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/span.hpp>

#include <algorithm>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cpu
{

template <typename T, typename Transfer>
inline
slice_matching_functor<T, Transfer>::slice_matching_functor(
	slice_matching_layout_plan plan,
	const em::gridding_window &window,
	const parameters_type &parameters,
	const slice_matching_tuning &tuning
)
	: m_plan(std::move(plan))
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
		m_plan.get_input_core(slice_matching_layout_plan::volume_input),
		m_plan.get_input_core(slice_matching_layout_plan::transform_input)
	)
	, m_parameters(parameters)
	, m_tuning(tuning)
{
}

template <typename T, typename Transfer>
template <typename... Outs, typename... Ins>
inline
void slice_matching_functor<T, Transfer>::operator()(
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	std::tuple<>,
	thread_pool &pool
) const
{
	using task_type = slice_matching_task<T, Transfer>;

	const slice_disc disc(
		m_plan.get_slice_extent(),
		find_widest_shell(std::get<Transfer::radial_index>(inputs))
	);
	const loop_schedule schedule(pool, 1);
	const auto table = Transfer::make_table(
		m_parameters,
		m_plan,
		std::get<Transfer::parameter_index>(inputs),
		disc,
		m_tuning,
		schedule
	);

	auto *output = std::get<0>(outputs);
	const auto kept_count =
		m_plan.get_kept_slice_layout().compute_element_count();
	const auto thread_count = schedule.get_concurrency();
	if (spreads_inside(kept_count, thread_count))
	{
		task_type task(m_plan, m_extractor, disc, table, schedule);
		for (std::size_t kept_slice = 0; kept_slice < kept_count; ++kept_slice)
		{
			task.run(kept_slice, output, inputs);
		}
		return;
	}

	std::vector<task_type> tasks;
	tasks.reserve(thread_count);
	for (std::size_t thread = 0; thread < thread_count; ++thread)
	{
		tasks.emplace_back(m_plan, m_extractor, disc, table, schedule.serial());
	}
	run_claimed_loop(
		schedule,
		kept_count,
		make_span(tasks),
		[&] (task_type &task, std::size_t kept_slice)
		{
			task.run(kept_slice, output, inputs);
		}
	);
}

template <typename T, typename Transfer>
inline
bool slice_matching_functor<T, Transfer>::spreads_inside(
	std::size_t kept_count,
	std::size_t thread_count
) const noexcept
{
	if (kept_count == 1)
	{
		return true;
	}

	const auto spread_count = m_plan.reduces_images()
		? 1
		: m_plan.get_image_layout().compute_element_count();
	return kept_count < thread_count && spread_count > kept_count;
}

template <typename T, typename Transfer>
inline
std::ptrdiff_t slice_matching_functor<T, Transfer>::find_widest_shell(
	const T *radial
) const
{
	const auto &layout = m_plan.get_input_layout(Transfer::radial_index);
	const auto &core = m_plan.get_input_core(Transfer::radial_index);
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
