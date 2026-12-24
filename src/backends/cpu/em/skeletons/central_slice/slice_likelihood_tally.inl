// SPDX-License-Identifier: GPL-3.0-only

#include "slice_likelihood_tally.hpp"

#include "slice_matching_operand_cores.hpp"

#include <rexlib/core/platform/assert.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
slice_likelihood_tally<T>::slice_likelihood_tally(
	const slice_matching_layout_plan &plan,
	std::size_t image_input
)
	: m_kernel(plan.get_slice_extent(), get_input_core(plan, image_input))
	, m_element_operand(plan.get_element_operand())
	, m_cross(plan.get_shift_layout().compute_element_count())
{
	REXLIB_ASSERT(plan.get_element_size() == 1);
}

template <typename T>
inline
void slice_likelihood_tally<T>::add(
	const complex_type *slice,
	const complex_type *image,
	const T *transfer,
	const slice_match_weights<T> &weights,
	const shift_selection<T> &shifts,
	std::ptrdiff_t first_element,
	double *sums
)
{
	const auto selected = shifts.get_indices();
	const auto power = m_kernel.match(
		slice,
		image,
		transfer,
		weights,
		shifts.get_phases(),
		selected,
		m_cross.data()
	);
	for (std::size_t i = 0; i < selected.size(); ++i)
	{
		const auto element =
			first_element + shifts.get_offset(selected[i], m_element_operand);
		sums[element] += 2.0 * m_cross[i] - power;
	}
}

} // namespace cpu
} // namespace rexlib
