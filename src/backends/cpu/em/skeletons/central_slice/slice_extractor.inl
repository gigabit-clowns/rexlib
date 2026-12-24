// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extractor.hpp"

#include "extraction_row.hpp"
#include "row_extraction_kernel.hpp"

#include <backends/cpu/skeletons/fourier/axis_phase.hpp>
#include <backends/cpu/loops/parallel_grain.hpp>

#include <rexlib/core/platform/assert.hpp>

#include <vector>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
slice_extractor<T>::slice_extractor(
	const em::gridding_window &window,
	const operand_core &slice_core,
	const operand_core &volume_core,
	const operand_core &transform_core
)
	: m_sincos(resolve_run_function<double>(sincos_elementary_function()))
	, m_window(window)
	, m_slice_core(slice_core)
	, m_volume_core(volume_core)
	, m_transform_core(transform_core)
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
void slice_extractor<T>::extract(
	const loop_schedule &inner,
	complex_type *slice,
	const prepared_slice_volume<T> &volume,
	const T *transform,
	const T *radial_weights,
	std::ptrdiff_t radial_stride,
	const slice_disc &disc
) const
{
	const auto n = m_slice_core.get_extent(0);
	const auto h = m_slice_core.get_extent(1);
	REXLIB_ASSERT(disc.get_extent() == n);
	REXLIB_ASSERT(volume.get_extent() == m_volume_core.get_extent(0));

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
	fill_axis_phase(m_sincos, phases.data(), h, n, -(centre + at(0, 3)));
	fill_axis_phase(m_sincos, phases.data() + h, n, n, -(centre + at(1, 3)));

	m_window.visit(
		[&] (const auto &window)
		{
			this->extract_rows(
				window,
				inner,
				slice,
				volume,
				frame,
				phases.data(),
				radial_weights,
				radial_stride,
				disc
			);
		}
	);
}

template <typename T>
inline
std::size_t slice_extractor<T>::get_guard() const noexcept
{
	const auto taps = m_window.visit(
		[] (const auto &evaluator)
		{
			return evaluator.get_tap_count();
		}
	);
	const auto reach = 2 * m_slice_core.get_extent(0);
	return taps + (m_volume_core.get_extent(0) + reach - 1) / reach;
}

template <typename T>
inline
std::size_t slice_extractor<T>::get_slice_cost() const noexcept
{
	return m_slice_core.get_extent(0) * m_row_cost;
}

template <typename T>
inline
std::size_t slice_extractor<T>::get_row_count() const noexcept
{
	return m_slice_core.get_extent(0);
}

template <typename T>
template <typename Window>
inline
void slice_extractor<T>::extract_rows(
	const Window &window,
	const loop_schedule &inner,
	complex_type *slice,
	const prepared_slice_volume<T> &volume,
	const slice_frame &frame,
	const complex_type *phases,
	const T *radial_weights,
	std::ptrdiff_t radial_stride,
	const slice_disc &disc
) const
{
	const auto n = m_slice_core.get_extent(0);
	const auto h = static_cast<std::ptrdiff_t>(m_slice_core.get_extent(1));
	const auto *x_phases = phases;
	const auto *y_phases = phases + h;

	inner.with_grain(grain_for_cost(m_row_cost)).run(
		n,
		[&] (std::size_t begin, std::size_t end)
		{
			row_extraction_kernel<T, Window> kernel(window, volume);

			for (auto index = begin; index < end; ++index)
			{
				const auto stored_row = static_cast<std::ptrdiff_t>(index);
				const auto k_y = disc.get_frequency(index);
				const auto count = disc.get_column_count(index);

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

				const auto k_y_value = static_cast<double>(k_y);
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
						radial_stride,
						disc.get_last_shell()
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
