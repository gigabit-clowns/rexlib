// SPDX-License-Identifier: GPL-3.0-only

#include "row_extraction_kernel.hpp"

#include <backends/cpu/em/skeletons/central_slice/shell_weights.hpp>

#include <algorithm>

namespace rexlib
{
namespace cpu
{

template <typename T, typename Window, typename VolumePhase>
inline
row_extraction_kernel<T, Window, VolumePhase>::row_extraction_kernel(
	const Window &window,
	const VolumePhase &phase,
	std::size_t volume_extent,
	const operand_core &volume_core,
	const complex_type *volume
)
	: m_window(&window)
	, m_phase(&phase)
	, m_extent(static_cast<std::ptrdiff_t>(volume_extent))
	, m_half_extent(static_cast<std::ptrdiff_t>(volume_extent / 2))
	, m_lowest_mirrored(
		volume_extent % 2 == 0 ? 1 - m_half_extent : -m_half_extent
	)
	, m_volume_strides({{
		volume_core.get_stride(0),
		volume_core.get_stride(1),
		volume_core.get_stride(2)
	}})
	, m_volume(volume)
{
	for (auto &weights : m_window_weights)
	{
		weights.resize(chunk_size * window.get_tap_count());
	}
}

template <typename T, typename Window, typename VolumePhase>
inline
void row_extraction_kernel<T, Window, VolumePhase>::extract(
	const extraction_row<T> &row,
	std::ptrdiff_t begin,
	std::ptrdiff_t end
)
{
	std::array<coordinate_array_type, 3> coordinates{};
	std::array<index_array_type, 3> first_voxels{};
	coordinate_array_type radial_weights{};

	const auto y_phase = row.get_y_phase();
	const auto *x_phases = row.get_x_phases();
	auto *samples = row.get_samples();
	const auto sample_stride = row.get_sample_stride();

	const auto step = static_cast<std::ptrdiff_t>(chunk_size);
	for (auto k = begin; k < end; k += step)
	{
		const auto count =
			static_cast<std::int32_t>(std::min(end - k, step));

		const auto first = static_cast<T>(k);
		for (std::size_t axis = 0; axis < 3; ++axis)
		{
			const auto base = static_cast<T>(row.get_base()[axis]);
			const auto axis_step = static_cast<T>(row.get_step()[axis]);
			auto *axis_coordinates = coordinates[axis].data();
			for (std::int32_t i = 0; i < count; ++i)
			{
				axis_coordinates[i] =
					base + (first + static_cast<T>(i)) * axis_step;
			}
			m_window->place(
				axis_coordinates,
				count,
				first_voxels[axis].data(),
				m_window_weights[axis].data(),
				chunk_size
			);
		}

		fill_shell_weights(
			row.get_radial_weights(),
			row.get_radial_stride(),
			row.get_last_shell(),
			row.get_k_y(),
			k,
			count,
			radial_weights.data()
		);

		for (std::int32_t i = 0; i < count; ++i)
		{
			const auto sample = static_cast<std::size_t>(i);
			const auto k_x = k + i;
			auto &result = samples[k_x * sample_stride];
			const auto radial_weight = radial_weights[sample];
			if (radial_weight == T(0))
			{
				result = complex_type();
				continue;
			}

			const auto value = gather(
				i,
				first_voxels[0][sample],
				first_voxels[1][sample],
				first_voxels[2][sample]
			);
			const auto x_phase = x_phases[k_x];
			const auto phase_real =
				x_phase.real() * y_phase.real() -
				x_phase.imag() * y_phase.imag();
			const auto phase_imaginary =
				x_phase.real() * y_phase.imag() +
				x_phase.imag() * y_phase.real();
			result = complex_type(
				radial_weight * (
					value.real() * phase_real -
					value.imag() * phase_imaginary
				),
				radial_weight * (
					value.real() * phase_imaginary +
					value.imag() * phase_real
				)
			);
		}
	}
}

template <typename T, typename Window, typename VolumePhase>
inline
typename row_extraction_kernel<T, Window, VolumePhase>::complex_type
row_extraction_kernel<T, Window, VolumePhase>::gather(
	std::ptrdiff_t sample,
	std::ptrdiff_t first_x,
	std::ptrdiff_t first_y,
	std::ptrdiff_t first_z
) const noexcept
{
	const auto taps = static_cast<std::ptrdiff_t>(m_window->get_tap_count());
	const auto stored_x =
		tap_range::clip(first_x, taps, 0, m_half_extent);
	const auto folded_x = tap_range::clip(
		first_x, taps, -m_half_extent, m_lowest_mirrored - 1
	);
	const auto conjugate_x =
		tap_range::clip(first_x, taps, m_lowest_mirrored, -1);
	const auto taps_y =
		tap_range::clip(first_y, taps, -m_half_extent, m_half_extent);
	const auto taps_z =
		tap_range::clip(first_z, taps, -m_half_extent, m_half_extent);
	const auto *windows_y = m_window_weights[1].data();
	const auto *windows_z = m_window_weights[2].data();
	const auto stride = static_cast<std::ptrdiff_t>(chunk_size);

	T stored_real(0);
	T stored_imaginary(0);
	T conjugate_real(0);
	T conjugate_imaginary(0);
	for (auto tz = taps_z.get_begin(); tz < taps_z.get_end(); ++tz)
	{
		const auto z = first_z + tz;
		const auto window_z = windows_z[tz * stride + sample];
		for (auto ty = taps_y.get_begin(); ty < taps_y.get_end(); ++ty)
		{
			const auto y = first_y + ty;
			const auto window = window_z * windows_y[ty * stride + sample];
			add_row(
				y, z, first_x, 1, stored_x, sample, window,
				stored_real, stored_imaginary
			);
			add_row(
				y, z, first_x, -1, folded_x, sample, window,
				stored_real, stored_imaginary
			);
			add_row(
				-y, -z, first_x, -1, conjugate_x, sample, window,
				conjugate_real, conjugate_imaginary
			);
		}
	}

	return complex_type(
		stored_real + conjugate_real,
		stored_imaginary - conjugate_imaginary
	);
}

template <typename T, typename Window, typename VolumePhase>
inline
void row_extraction_kernel<T, Window, VolumePhase>::add_row(
	std::ptrdiff_t y,
	std::ptrdiff_t z,
	std::ptrdiff_t first_x,
	std::ptrdiff_t direction,
	const tap_range &taps,
	std::ptrdiff_t sample,
	T window,
	T &real,
	T &imaginary
) const noexcept
{
	if (taps.is_empty())
	{
		return;
	}

	const auto stored_y = get_stored(y);
	const auto stored_z = get_stored(z);
	const auto *row = m_volume +
		stored_z * m_volume_strides[0] +
		stored_y * m_volume_strides[1];
	const auto x_stride = m_volume_strides[2];
	const auto *windows_x = m_window_weights[0].data();
	const auto stride = static_cast<std::ptrdiff_t>(chunk_size);

	T row_real(0);
	T row_imaginary(0);
	for (auto tx = taps.get_begin(); tx < taps.get_end(); ++tx)
	{
		const auto x = direction * (first_x + tx);
		const auto &voxel = row[x * x_stride];
		const factor_type factor =
			windows_x[tx * stride + sample] * m_phase->get_x_factor(x);
		add_conjugated(
			factor, voxel.real(), voxel.imag(), row_real, row_imaginary
		);
	}

	const factor_type factor =
		window * m_phase->get_row_factor(stored_y, stored_z);
	add_conjugated(factor, row_real, row_imaginary, real, imaginary);
}

template <typename T, typename Window, typename VolumePhase>
inline
std::ptrdiff_t row_extraction_kernel<T, Window, VolumePhase>::get_stored(
	std::ptrdiff_t frequency
) const noexcept
{
	return frequency < 0 ? frequency + m_extent : frequency;
}

template <typename T, typename Window, typename VolumePhase>
inline
void row_extraction_kernel<T, Window, VolumePhase>::add_conjugated(
	T factor,
	T value_real,
	T value_imaginary,
	T &real,
	T &imaginary
) noexcept
{
	real += factor * value_real;
	imaginary += factor * value_imaginary;
}

template <typename T, typename Window, typename VolumePhase>
inline
void row_extraction_kernel<T, Window, VolumePhase>::add_conjugated(
	const complex_type &factor,
	T value_real,
	T value_imaginary,
	T &real,
	T &imaginary
) noexcept
{
	real += factor.real() * value_real + factor.imag() * value_imaginary;
	imaginary += factor.real() * value_imaginary - factor.imag() * value_real;
}

} // namespace cpu
} // namespace rexlib
