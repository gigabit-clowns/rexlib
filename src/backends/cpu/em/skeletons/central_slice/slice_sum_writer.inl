// SPDX-License-Identifier: GPL-3.0-only

#include "slice_sum_writer.hpp"

#include "slice_matching_operand_cores.hpp"

#include <backends/cpu/loops/layout_run_walk.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
slice_sum_writer<T>::slice_sum_writer(const slice_matching_layout_plan &plan)
	: m_plan(&plan)
{
	const auto &layout = plan.get_element_layout();
	const auto operand_count = layout.get_number_of_operands();
	m_run_strides.reserve(operand_count);
	for (std::size_t operand = 0; operand < operand_count; ++operand)
	{
		m_run_strides.push_back(
			layout.get_rank() > 0 ? layout.get_strides(operand)[0] : 0
		);
	}

	const auto output_count = plan.get_output_count();
	m_sample_counts.reserve(output_count);
	for (std::size_t output = 0; output < output_count; ++output)
	{
		m_sample_counts.push_back(
			append_core_offsets(get_output_core(plan, output), m_output_offsets)
		);
		append_core_offsets(
			get_input_core(plan, output),
			m_accumulator_offsets
		);
	}
}

template <typename T>
inline
void slice_sum_writer<T>::write(
	span<T *const> outputs,
	span<const T *const> accumulators,
	const double *sums
)
{
	const auto &layout = m_plan->get_element_layout();
	const auto output_count = m_sample_counts.size();
	const auto element_size = m_plan->get_element_size();
	walk_layout_runs(
		layout,
		m_cursor,
		0,
		layout.compute_element_count(),
		[&] (std::size_t element, std::size_t count)
		{
			const auto offsets = m_cursor.get_offsets();
			const auto *added = sums + element * element_size;
			for (std::size_t i = 0; i < count; ++i)
			{
				const auto step = static_cast<std::ptrdiff_t>(i);
				std::size_t sample = 0;
				for (std::size_t output = 0; output < output_count; ++output)
				{
					const auto operand = output_count + output;
					const auto *from =
						accumulators[output] +
						offsets[output] +
						step * m_run_strides[output];
					auto *to =
						outputs[output] +
						offsets[operand] +
						step * m_run_strides[operand];
					const auto end = sample + m_sample_counts[output];
					for (; sample < end; ++sample)
					{
						to[m_output_offsets[sample]] = static_cast<T>(
							static_cast<double>(
								from[m_accumulator_offsets[sample]]
							) +
							added[sample]
						);
					}
				}
				added += element_size;
			}
		}
	);
}

template <typename T>
inline
std::size_t slice_sum_writer<T>::append_core_offsets(
	const operand_core &core,
	std::vector<std::ptrdiff_t> &offsets
)
{
	const auto first = offsets.size();
	offsets.push_back(0);
	for (std::size_t axis = 0; axis < core.get_rank(); ++axis)
	{
		const auto count = offsets.size() - first;
		const auto extent = core.get_extent(axis);
		const auto stride = core.get_stride(axis);
		offsets.resize(first + count * extent);
		for (std::size_t i = count; i-- > 0;)
		{
			for (std::size_t j = extent; j-- > 0;)
			{
				offsets[first + i * extent + j] =
					offsets[first + i] +
					static_cast<std::ptrdiff_t>(j) * stride;
			}
		}
	}
	return offsets.size() - first;
}

} // namespace cpu
} // namespace rexlib
