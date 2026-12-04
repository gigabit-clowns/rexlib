// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extraction_kernel.hpp"

#include "extraction_row.hpp"
#include "row_extraction_kernel.hpp"

#include <backends/cpu/skeletons/fourier/axis_phase.hpp>
#include <backends/cpu/loops/parallel_grain.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
slice_extraction_kernel<T>::slice_extraction_kernel(
	const em::gridding_window &window,
	const operand_core &slice_core,
	const operand_core &volume_core,
	const operand_core &transform_core,
	std::ptrdiff_t radial_stride
)
	: m_window(window)
	, m_phase(make_phase(volume_core.get_extent(0)))
	, m_slice_core(slice_core)
	, m_volume_core(volume_core)
	, m_transform_core(transform_core)
	, m_radial_stride(radial_stride)
	, m_row_cost(0)
{
	const auto taps = m_window.visit(
		[] (const auto &evaluator)
		{
			return evaluator.get_tap_count();
		}
	);
	m_row_cost = slice_core.get_extent(1) * taps * taps * taps;
}

template <typename T>
inline
void slice_extraction_kernel<T>::operator()(
	const batched_core_layout_plan& /*plan*/,
	const loop_schedule &inner,
	complex_type *slice,
	const complex_type *volume,
	const T *transform,
	const T *radial_weights
) const
{
	const auto n = m_slice_core.get_extent(0);
	const auto h = m_slice_core.get_extent(1);
	const auto row_stride = m_transform_core.get_stride(0);
	const auto column_stride = m_transform_core.get_stride(1);
	const auto at = [=] (std::size_t row, std::size_t column)
	{
		return static_cast<double>(transform[
			static_cast<std::ptrdiff_t>(row) * row_stride +
			static_cast<std::ptrdiff_t>(column) * column_stride
		]);
	};
	const slice_frame frame(
		{{ at(0, 0), at(0, 1), at(0, 2) }},
		{{ at(1, 0), at(1, 1), at(1, 2) }},
		static_cast<double>(m_volume_core.get_extent(0)) /
			static_cast<double>(n)
	);

	const auto half_extent = n / 2;
	const auto centre = static_cast<double>(half_extent);
	std::vector<complex_type> phases(h + n);
	fill_axis_phase(phases.data(), h, n, -(centre + at(0, 3)));
	fill_axis_phase(phases.data() + h, n, n, -(centre + at(1, 3)));

	const auto last_shell = find_last_shell(radial_weights);
	m_window.visit(
		[&] (const auto &window)
		{
			boost::variant2::visit(
				[&] (const auto &phase)
				{
					this->extract_rows(
						window,
						phase,
						inner,
						slice,
						volume,
						frame,
						phases.data(),
						radial_weights,
						last_shell
					);
				},
				m_phase
			);
		}
	);
}

template <typename T>
inline
std::size_t slice_extraction_kernel<T>::get_element_cost() const noexcept
{
	return m_slice_core.get_extent(0) * m_row_cost;
}

template <typename T>
inline
std::size_t slice_extraction_kernel<T>::get_inner_count() const noexcept
{
	return m_slice_core.get_extent(0);
}

template <typename T>
inline
typename slice_extraction_kernel<T>::phase_type
slice_extraction_kernel<T>::make_phase(std::size_t volume_extent)
{
	if (volume_extent % 2 == 0)
	{
		return alternating_sign<T>();
	}

	return tabulated_phase<T>(volume_extent);
}

template <typename T>
inline
std::ptrdiff_t slice_extraction_kernel<T>::find_last_shell(
	const T *radial_weights
) const noexcept
{
	std::ptrdiff_t last_shell = -1;
	const auto shell_count =
		static_cast<std::ptrdiff_t>(m_slice_core.get_extent(1));
	for (std::ptrdiff_t shell = 0; shell < shell_count; ++shell)
	{
		if (radial_weights[shell * m_radial_stride] != T(0))
		{
			last_shell = shell;
		}
	}
	return last_shell;
}

template <typename T>
template <typename Window, typename VolumePhase>
inline
void slice_extraction_kernel<T>::extract_rows(
	const Window &window,
	const VolumePhase &phase,
	const loop_schedule &inner,
	complex_type *slice,
	const complex_type *volume,
	const slice_frame &frame,
	const complex_type *phases,
	const T *radial_weights,
	std::ptrdiff_t last_shell
) const
{
	const auto n = static_cast<std::ptrdiff_t>(m_slice_core.get_extent(0));
	const auto h = static_cast<std::ptrdiff_t>(m_slice_core.get_extent(1));
	const auto *x_phases = phases;
	const auto *y_phases = phases + h;

	// The columns and the rows of an even extent stop short of its Nyquist
	// frequency.
	const auto last_column = h - (n % 2 == 0 ? 2 : 1);
	const auto highest_row = n % 2 == 0 ? n / 2 - 1 : n / 2;
	const auto radius = static_cast<double>(last_shell) + 0.5;
	const auto widest =
		std::min(last_column, static_cast<std::ptrdiff_t>(radius));
	const auto farthest_row = std::min(highest_row, widest);

	inner.with_grain(grain_for_cost(m_row_cost)).run(
		static_cast<std::size_t>(n),
		[&] (std::size_t begin, std::size_t end)
		{
			row_extraction_kernel<T, Window, VolumePhase> kernel(
				window,
				phase,
				m_volume_core.get_extent(0),
				m_volume_core,
				volume
			);

			for (auto index = begin; index < end; ++index)
			{
				const auto stored_row = static_cast<std::ptrdiff_t>(index);
				const auto k_y =
					stored_row < (n + 1) / 2 ? stored_row : stored_row - n;
				const auto k_y_value = static_cast<double>(k_y);
				const auto reach = radius * radius - k_y_value * k_y_value;

				std::ptrdiff_t count = 0;
				if (last_shell >= 0 && std::abs(k_y) <= farthest_row &&
					reach >= 0.0)
				{
					const auto last = std::min(
						widest,
						static_cast<std::ptrdiff_t>(std::sqrt(reach))
					);
					count = last + 1;
				}

				auto *samples = slice + stored_row * m_slice_core.get_stride(0);
				const auto sample_stride = m_slice_core.get_stride(1);
				for (auto column = count; column < h; ++column)
				{
					samples[column * sample_stride] = complex_type();
				}
				if (count == 0)
				{
					continue;
				}

				const auto &y_step = frame.get_y_step();
				const volume_frequency base = {{
					k_y_value * y_step[0],
					k_y_value * y_step[1],
					k_y_value * y_step[2]
				}};
				kernel.extract(
					extraction_row<T>(
						k_y,
						base,
						frame.get_x_step(),
						samples,
						sample_stride,
						x_phases,
						y_phases[stored_row],
						radial_weights,
						m_radial_stride,
						last_shell
					),
					0,
					count
				);
			}
		}
	);
}

} // namespace cpu
} // namespace rexlib
