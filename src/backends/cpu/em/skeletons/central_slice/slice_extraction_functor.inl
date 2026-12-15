// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extraction_functor.hpp"

#include <backends/cpu/loops/batch_loop.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
slice_extraction_functor<T>::slice_extraction_functor(
	slice_extraction_kernel<T> kernel,
	batched_core_layout_plan plan,
	operand_descriptor volume,
	std::shared_ptr<prepared_slice_volumes<T>> volumes
)
	: m_kernel(std::move(kernel))
	, m_plan(std::move(plan))
	, m_volume(std::move(volume))
	, m_volumes(std::move(volumes))
{
}

template <typename T>
inline
void slice_extraction_functor<T>::operator()(
	std::tuple<complex_type*> outputs,
	std::tuple<const complex_type*, const T*, const T*> inputs,
	std::tuple<>,
	span<const content_stamp> input_stamps,
	thread_pool &pool
) const
{
	if (m_plan.get_batch_layout().compute_element_count() == 0)
	{
		return;
	}

	const loop_schedule schedule(pool, 1);
	prepared_slice_volumes_source source{ m_volume, m_kernel.get_guard() };
	source.volume.set_content_stamp(input_stamps[0]);
	const auto *operand = std::get<0>(inputs);
	const auto volumes = m_volumes->read(source, operand, schedule);

	run_batch_loop(
		[this, operand, &volumes] (
			const loop_schedule &inner,
			complex_type *slice,
			const complex_type *volume,
			const T *transform,
			const T *radial_weights
		)
		{
			m_kernel(
				inner,
				slice,
				volumes->find(volume - operand),
				transform,
				radial_weights
			);
		},
		m_plan.get_batch_layout(),
		no_index_tag(),
		schedule,
		m_kernel.get_element_cost(),
		m_kernel.get_inner_count(),
		std::get<0>(outputs),
		std::get<0>(inputs),
		std::get<1>(inputs),
		std::get<2>(inputs)
	);
}

} // namespace cpu
} // namespace rexlib
