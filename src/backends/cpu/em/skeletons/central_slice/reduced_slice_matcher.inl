// SPDX-License-Identifier: GPL-3.0-only

#include "reduced_slice_matcher.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T, typename Transfer, typename Statistic>
inline
reduced_slice_matcher<T, Transfer, Statistic>::reduced_slice_matcher(
	const slice_matching_layout_plan &plan,
	const slice_extractor<T> &extractor,
	const prepared_slice_volume_set<T> &volumes,
	const slice_disc &disc,
	const table_type &table
)
	: m_plan(&plan)
	, m_extractor(&extractor)
	, m_volumes(&volumes)
	, m_disc(disc)
	, m_matcher(plan, table)
	, m_image_count(plan.get_image_layout().compute_element_count())
	, m_marks_step_with_slices(false)
	, m_slice(plan.get_slice_extent() * (plan.get_slice_extent() / 2 + 1))
{
	const auto &reduced_layout = plan.get_reduced_slice_layout();
	for (std::size_t axis = 0; axis < reduced_layout.get_rank(); ++axis)
	{
		m_marks_step_with_slices =
			m_marks_step_with_slices ||
			reduced_layout.get_strides(Statistic::mark_index)[axis] != 0;
	}
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
bool reduced_slice_matcher<T, Transfer, Statistic>::may_match(
	span<const std::ptrdiff_t> kept,
	const std::tuple<const Ins*...> &inputs
)
{
	if (m_disc.get_last_shell() < 0)
	{
		return false;
	}
	if (m_marks_step_with_slices)
	{
		return true;
	}

	m_offsets.assign(kept.begin(), kept.end());
	return has_live_image(inputs);
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
bool reduced_slice_matcher<T, Transfer, Statistic>::extract(
	span<const std::ptrdiff_t> kept,
	std::size_t reduced_slice,
	const std::tuple<const Ins*...> &inputs,
	const loop_schedule &inner
)
{
	const T unit_weight(1);

	m_plan->get_reduced_slice_layout().seek(m_cursor, reduced_slice);
	const auto reduced = m_cursor.get_offsets();
	m_offsets.resize(kept.size());
	for (std::size_t operand = 0; operand < kept.size(); ++operand)
	{
		m_offsets[operand] = kept[operand] + reduced[operand];
	}
	if (m_marks_step_with_slices && !has_live_image(inputs))
	{
		return false;
	}

	m_extractor->extract(
		inner,
		m_slice.data(),
		m_volumes->find(m_offsets[Statistic::volume_index]),
		std::get<Statistic::transform_index>(inputs) +
			m_offsets[Statistic::transform_index],
		&unit_weight,
		0,
		m_disc
	);
	return true;
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
void reduced_slice_matcher<T, Transfer, Statistic>::match_images(
	const std::tuple<const Ins*...> &inputs,
	double *sums
)
{
	for (std::size_t image = 0; image < m_image_count; ++image)
	{
		match_image(*this, image, inputs, sums);
	}
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
void reduced_slice_matcher<T, Transfer, Statistic>::match_image(
	const reduced_slice_matcher &extracted,
	std::size_t image,
	const std::tuple<const Ins*...> &inputs,
	double *sums
)
{
	m_matcher.match(
		extracted.m_slice.data(),
		make_span(extracted.m_offsets),
		image,
		inputs,
		sums
	);
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
bool reduced_slice_matcher<T, Transfer, Statistic>::has_live_image(
	const std::tuple<const Ins*...> &inputs
)
{
	for (std::size_t image = 0; image < m_image_count; ++image)
	{
		if (m_matcher.has_live_shift(make_span(m_offsets), image, inputs))
		{
			return true;
		}
	}
	return false;
}

} // namespace cpu
} // namespace rexlib
