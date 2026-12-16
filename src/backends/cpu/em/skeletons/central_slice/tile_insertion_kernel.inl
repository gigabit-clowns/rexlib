// SPDX-License-Identifier: GPL-3.0-only

#include "tile_insertion_kernel.hpp"

#include "virtual_row.hpp"

#include <backends/cpu/em/skeletons/central_slice/row_interval.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <
	typename T,
	typename Window,
	typename VolumePhase,
	typename SampleWeight
>
inline
tile_insertion_kernel<T, Window, VolumePhase, SampleWeight>::
tile_insertion_kernel(
	row_kernel_type row_kernel,
	std::size_t slice_extent,
	const operand_core &slice_core,
	const operand_core &radial_core
)
	: m_row_kernel(std::move(row_kernel))
	, m_slice_extent(static_cast<std::ptrdiff_t>(slice_extent))
	, m_row_stride(slice_core.get_stride(0))
	, m_column_stride(slice_core.get_stride(1))
	, m_radial_stride(radial_core.get_stride(0))
	, m_z_count(0)
	, m_y_count(0)
	, m_x_count(0)
{
}

template <
	typename T,
	typename Window,
	typename VolumePhase,
	typename SampleWeight
>
inline
void tile_insertion_kernel<T, Window, VolumePhase, SampleWeight>::set_tile(
	complex_type *numerator,
	T *denominator,
	const volume_tile &tile
) noexcept
{
	m_row_kernel.bind(numerator, denominator);
	m_z_count = tile.list_z_frequencies(m_z_intervals);
	m_y_count = tile.list_y_frequencies(m_y_intervals);
	m_x_count = tile.list_x_frequencies(m_x_intervals);
}

template <
	typename T,
	typename Window,
	typename VolumePhase,
	typename SampleWeight
>
inline
void tile_insertion_kernel<T, Window, VolumePhase, SampleWeight>::insert(
	const slice_entry &entry,
	const slice_state_type &state,
	const complex_type *slice,
	const T *radial,
	const complex_type *phases
)
{
	if (entry.get_last_shell() < 0 || entry.get_weight() == 0.0)
	{
		return;
	}

	for (int half = 0; half < 2; ++half)
	{
		insert_half(half == 1, entry, state, slice, radial, phases);
	}
}

template <
	typename T,
	typename Window,
	typename VolumePhase,
	typename SampleWeight
>
inline
void tile_insertion_kernel<T, Window, VolumePhase, SampleWeight>::insert_half(
	bool negated,
	const slice_entry &entry,
	const slice_state_type &state,
	const complex_type *slice,
	const T *radial,
	const complex_type *phases
)
{
	const auto n = m_slice_extent;
	const auto h = n / 2 + 1;
	const auto last_column = h - (n % 2 == 0 ? 2 : 1);
	const auto last_shell = entry.get_last_shell();
	const auto weight = static_cast<T>(entry.get_weight());
	const auto *x_phases = phases;
	const auto *y_phases = phases + h;
	const auto radius = static_cast<double>(last_shell) + 0.5;
	const auto widest =
		std::min(last_column, static_cast<std::ptrdiff_t>(radius));

	// The rows of an even extent stop short of its Nyquist frequency.
	const auto highest_row = n % 2 == 0 ? n / 2 - 1 : n / 2;
	const auto first_row = std::max(-highest_row, -widest);
	const auto last_row = std::min(highest_row, widest);

	const std::ptrdiff_t first = negated ? 1 : 0;
	const auto signed_scale = negated ? -1.0 : 1.0;
	// The row kernel places a sample at a frequency it computes in T, from
	// the base and the step rounded to T: within three roundings of T of
	// the terms, and the window rounds once more as it places it.
	const auto placement_rounding =
		4.0 * static_cast<double>(std::numeric_limits<T>::epsilon());
	const auto &x_frame = entry.get_frame().get_x_step();
	const auto &y_frame = entry.get_frame().get_y_step();
	const volume_frequency step = {{
		signed_scale * x_frame[0],
		signed_scale * x_frame[1],
		signed_scale * x_frame[2]
	}};
	const volume_frequency y_step = {{
		signed_scale * y_frame[0],
		signed_scale * y_frame[1],
		signed_scale * y_frame[2]
	}};

	const auto box_count = m_z_count * m_y_count * m_x_count;
	for (std::size_t box = 0; box < box_count; ++box)
	{
		m_row_kernel.set_box(
			m_z_intervals[box / (m_y_count * m_x_count)],
			m_y_intervals[box / m_x_count % m_y_count],
			m_x_intervals[box % m_x_count]
		);
		const auto reach = m_row_kernel.get_reach();
		if (!reach.overlaps(entry.get_span()))
		{
			continue;
		}
		const auto rows = bound_rows(
			step,
			y_step,
			reach,
			first,
			widest,
			first_row,
			last_row,
			placement_rounding
		);

		for (auto k_y = rows.get_begin(); k_y < rows.get_end(); ++k_y)
		{
			const auto k_y_value = static_cast<double>(k_y);
			const auto chord = radius * radius - k_y_value * k_y_value;
			if (chord < 0.0)
			{
				continue;
			}
			const auto last = std::min(
				widest,
				static_cast<std::ptrdiff_t>(std::sqrt(chord))
			);
			if (first > last)
			{
				continue;
			}

			const volume_frequency base = {{
				k_y_value * y_step[0],
				k_y_value * y_step[1],
				k_y_value * y_step[2]
			}};
			const auto interval = clip_row(
				base, step, reach, first, last, placement_rounding
			);
			if (interval.is_empty())
			{
				continue;
			}

			const auto stored_row = k_y < 0 ? k_y + n : k_y;
			const virtual_row<T> row(
				negated,
				stored_row,
				k_y_value,
				base,
				step,
				slice + stored_row * m_row_stride,
				m_column_stride,
				x_phases,
				y_phases[stored_row],
				radial,
				m_radial_stride,
				last_shell,
				weight
			);
			m_row_kernel.insert(
				row,
				state,
				interval.get_begin(),
				interval.get_end()
			);
		}
	}
}

} // namespace cpu
} // namespace rexlib
