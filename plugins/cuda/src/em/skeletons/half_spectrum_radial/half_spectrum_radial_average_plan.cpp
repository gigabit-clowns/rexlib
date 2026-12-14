// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_radial_average_plan.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

half_spectrum_radial_average_geometry make_geometry(
	const batched_core_plan &plan
)
{
	const auto &spectrum = plan.get_input_core(0);
	const auto rank = spectrum.get_rank();
	if (rank != 2 && rank != 3)
	{
		throw std::invalid_argument(
			"half_spectrum_radial_average_plan: The half spectrum must have "
			"two or three core axes."
		);
	}

	const auto extent = static_cast<std::uint64_t>(spectrum.get_extent(0));
	if (extent == 0)
	{
		throw std::invalid_argument(
			"half_spectrum_radial_average_plan: The half spectrum must be that "
			"of a signal of at least one sample."
		);
	}
	std::uint64_t row_count = 1;
	for (std::size_t axis = 0; axis + 1 < rank; ++axis)
	{
		if (static_cast<std::uint64_t>(spectrum.get_extent(axis)) != extent)
		{
			throw std::invalid_argument(
				"half_spectrum_radial_average_plan: The leading axes of the "
				"half spectrum must share their extent."
			);
		}
		row_count *= extent;
	}
	const portable::half_spectrum_frequencies frequencies(extent);
	if (static_cast<std::uint64_t>(spectrum.get_extent(rank - 1)) !=
		frequencies.get_shell_count() ||
		static_cast<std::uint64_t>(plan.get_output_core(0).get_extent(0)) !=
		frequencies.get_shell_count())
	{
		throw std::invalid_argument(
			"half_spectrum_radial_average_plan: The last axis of the half "
			"spectrum and the averages must have N / 2 + 1 elements."
		);
	}

	half_spectrum_radial_average_geometry geometry = {
		frequencies,
		portable::half_spectrum_slabs(row_count),
		{0, 0, 0},
		plan.get_output_core(0).get_stride(0)
	};
	for (std::size_t axis = 0; axis < rank; ++axis)
	{
		geometry.spectrum_strides[axis] = spectrum.get_stride(axis);
	}
	return geometry;
}

} // anonymous namespace

half_spectrum_radial_average_plan::half_spectrum_radial_average_plan(
	batched_core_plan plan,
	std::size_t scratch_limit
)
	: m_plan(std::move(plan))
	, m_geometry(make_geometry(m_plan))
	, m_group_size(0)
	, m_scratch_size(0)
{
	const auto batch_count = m_plan.get_layout().get_kernel_element_count();
	const auto element_bytes = m_geometry.slabs.get_slab_count() *
		m_geometry.frequencies.get_shell_count() *
		sizeof(half_spectrum_shell_partial);
	m_group_size = std::min<std::uint64_t>(
		batch_count,
		std::max<std::uint64_t>(scratch_limit / element_bytes, 1)
	);
	m_scratch_size = static_cast<std::size_t>(m_group_size * element_bytes);
}

const batched_core_plan&
half_spectrum_radial_average_plan::get_batched_core_plan() const noexcept
{
	return m_plan;
}

const half_spectrum_radial_average_geometry&
half_spectrum_radial_average_plan::get_geometry() const noexcept
{
	return m_geometry;
}

std::uint64_t half_spectrum_radial_average_plan::get_group_size() const noexcept
{
	return m_group_size;
}

std::size_t half_spectrum_radial_average_plan::get_scratch_size() const noexcept
{
	return m_scratch_size;
}

} // namespace cuda
} // namespace rexlib
