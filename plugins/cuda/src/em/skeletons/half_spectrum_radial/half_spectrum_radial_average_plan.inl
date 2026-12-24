// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_radial_average_plan.hpp"

#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <utility>

namespace rexlib
{
namespace cuda
{

template <std::size_t Inputs>
inline
half_spectrum_radial_average_plan<Inputs>::half_spectrum_radial_average_plan(
	batched_core_plan plan,
	std::size_t partial_size,
	std::size_t scratch_limit
)
	: m_plan(std::move(plan))
	, m_geometry(make_geometry(m_plan))
	, m_group_size(0)
	, m_scratch_size(0)
{
	const auto batch_count = m_plan.get_layout().get_kernel_element_count();
	const auto element_bytes = m_geometry.slabs.get_slab_count() *
		m_geometry.frequencies.get_shell_count() * partial_size;
	m_group_size = std::min<std::uint64_t>(
		batch_count,
		std::max<std::uint64_t>(scratch_limit / element_bytes, 1)
	);
	m_scratch_size = static_cast<std::size_t>(m_group_size * element_bytes);
}

template <std::size_t Inputs>
inline
const batched_core_plan&
half_spectrum_radial_average_plan<Inputs>::
get_batched_core_plan() const noexcept
{
	return m_plan;
}

template <std::size_t Inputs>
inline
const half_spectrum_radial_average_geometry<Inputs>&
half_spectrum_radial_average_plan<Inputs>::get_geometry() const noexcept
{
	return m_geometry;
}

template <std::size_t Inputs>
inline
std::uint64_t
half_spectrum_radial_average_plan<Inputs>::get_group_size() const noexcept
{
	return m_group_size;
}

template <std::size_t Inputs>
inline
std::size_t
half_spectrum_radial_average_plan<Inputs>::get_scratch_size() const noexcept
{
	return m_scratch_size;
}

template <std::size_t Inputs>
inline
half_spectrum_radial_average_geometry<Inputs>
half_spectrum_radial_average_plan<Inputs>::make_geometry(
	const batched_core_plan &plan
)
{
	const auto rank = plan.get_input_core(0).get_rank();
	REXLIB_ASSERT(rank == 2 || rank == 3);

	const auto extent =
		static_cast<std::uint64_t>(plan.get_input_core(0).get_extent(0));
	REXLIB_ASSERT(extent > 0);
	std::uint64_t row_count = 1;
	for (std::size_t axis = 0; axis + 1 < rank; ++axis)
	{
		row_count *= extent;
	}
	const portable::half_spectrum_frequencies frequencies(extent);
	REXLIB_ASSERT(
		static_cast<std::uint64_t>(plan.get_output_core(0).get_extent(0)) ==
		frequencies.get_shell_count()
	);

	half_spectrum_radial_average_geometry<Inputs> geometry = {
		frequencies,
		portable::half_spectrum_slabs(row_count),
		{},
		plan.get_output_core(0).get_stride(0)
	};
	for (std::size_t input = 0; input < Inputs; ++input)
	{
		const auto &spectrum = plan.get_input_core(input);
		REXLIB_ASSERT(spectrum.get_rank() == rank);
		for (std::size_t axis = 0; axis < rank; ++axis)
		{
			REXLIB_ASSERT(
				static_cast<std::uint64_t>(spectrum.get_extent(axis)) ==
				(axis + 1 < rank ? extent : frequencies.get_shell_count())
			);
			geometry.spectrum_strides[input][axis] = spectrum.get_stride(axis);
		}
	}
	return geometry;
}

} // namespace cuda
} // namespace rexlib
