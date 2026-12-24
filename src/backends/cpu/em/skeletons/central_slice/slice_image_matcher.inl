// SPDX-License-Identifier: GPL-3.0-only

#include "slice_image_matcher.hpp"

#include "slice_matching_operand_cores.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T, typename Transfer, typename Statistic>
inline
slice_image_matcher<T, Transfer, Statistic>::slice_image_matcher(
	const slice_matching_layout_plan &plan,
	const table_type &table
)
	: m_plan(&plan)
	, m_reader(table)
	, m_weights(plan.get_slice_extent())
	, m_shifts(
		plan.get_shift_layout(),
		plan.get_slice_extent(),
		Statistic::shift_index,
		get_input_core(plan, Statistic::shift_index).get_stride(0),
		Statistic::mark_index,
		Statistic::template get_skipping_mark<T>()
	)
	, m_tally(plan, Statistic::image_index)
	, m_radial(nullptr)
{
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
bool slice_image_matcher<T, Transfer, Statistic>::has_live_shift(
	span<const std::ptrdiff_t> slice_offsets,
	std::size_t image,
	const std::tuple<const Ins*...> &inputs
)
{
	m_plan->get_image_layout().seek(m_cursor, image);
	return m_shifts.selects_any(
		std::get<Statistic::mark_index>(inputs) +
			slice_offsets[Statistic::mark_index] +
			m_cursor.get_offsets()[Statistic::mark_index]
	);
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
void slice_image_matcher<T, Transfer, Statistic>::match(
	const complex_type *slice,
	span<const std::ptrdiff_t> slice_offsets,
	std::size_t image,
	const std::tuple<const Ins*...> &inputs,
	double *sums
)
{
	m_plan->get_image_layout().seek(m_cursor, image);
	const auto image_offsets = m_cursor.get_offsets();
	const auto offset_of = [&] (std::size_t operand)
	{
		return slice_offsets[operand] + image_offsets[operand];
	};

	m_shifts.select(
		std::get<Statistic::shift_index>(inputs) +
			offset_of(Statistic::shift_index),
		std::get<Statistic::mark_index>(inputs) +
			offset_of(Statistic::mark_index)
	);
	if (m_shifts.get_indices().empty())
	{
		return;
	}

	const auto *radial =
		std::get<Statistic::radial_index>(inputs) +
		offset_of(Statistic::radial_index);
	if (radial != m_radial)
	{
		m_radial = radial;
		m_weights.set_radial_weights(
			radial,
			get_input_core(*m_plan, Statistic::radial_index).get_stride(0)
		);
	}

	const auto *transfer = read_transfer(
		slice_offsets,
		image_offsets,
		inputs,
		typename Transfer::has_input_type()
	);
	m_tally.add(
		slice,
		std::get<Statistic::image_index>(inputs) +
			offset_of(Statistic::image_index),
		transfer,
		m_weights,
		m_shifts,
		image_offsets[m_plan->get_element_operand()],
		sums
	);
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
const T* slice_image_matcher<T, Transfer, Statistic>::read_transfer(
	span<const std::ptrdiff_t> slice_offsets,
	span<const std::ptrdiff_t> image_offsets,
	const std::tuple<const Ins*...> &inputs,
	std::true_type /*has_input*/
)
{
	const auto input = Statistic::transfer_index;
	const auto index = m_plan->get_index_operand(input);
	return m_reader.read(
		std::get<Statistic::transfer_index>(inputs) +
			slice_offsets[input] + image_offsets[input],
		static_cast<std::size_t>(slice_offsets[index] + image_offsets[index])
	);
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
const T* slice_image_matcher<T, Transfer, Statistic>::read_transfer(
	span<const std::ptrdiff_t> /*slice_offsets*/,
	span<const std::ptrdiff_t> /*image_offsets*/,
	const std::tuple<const Ins*...>& /*inputs*/,
	std::false_type /*has_input*/
)
{
	return m_reader.read();
}

} // namespace cpu
} // namespace rexlib
