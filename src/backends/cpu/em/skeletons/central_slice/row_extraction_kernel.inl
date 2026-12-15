// SPDX-License-Identifier: GPL-3.0-only

#include "row_extraction_kernel.hpp"

#include <backends/cpu/em/skeletons/central_slice/shell_weights.hpp>

#include <algorithm>

namespace rexlib
{
namespace cpu
{

template <typename T, typename Window>
inline
row_extraction_kernel<T, Window>::row_extraction_kernel(
	const Window &window,
	const prepared_slice_volume<T> &volume
)
	: m_window(&window)
	, m_volume(&volume)
	, m_taps(static_cast<std::ptrdiff_t>(window.get_tap_count()))
	, m_half_extent(static_cast<std::ptrdiff_t>(volume.get_extent() / 2))
	, m_reach(
		static_cast<std::ptrdiff_t>(
			volume.get_extent() / 2 + volume.get_guard()
		)
	)
	, m_is_guarded(volume.get_guard() + 1 >= window.get_tap_count())
	, m_is_even(volume.get_extent() % 2 == 0)
{
	for (auto &weights : m_window_weights)
	{
		weights.resize(chunk_size * window.get_tap_count());
	}
}

template <typename T, typename Window>
inline
void row_extraction_kernel<T, Window>::extract(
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

		const auto covered = covers(first_voxels, count);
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

			const voxel_type first_voxel = {{
				first_voxels[0][sample],
				first_voxels[1][sample],
				first_voxels[2][sample]
			}};
			const auto value = covered
				? gather_covered(i, first_voxel)
				: gather(i, first_voxel);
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

template <typename T, typename Window>
inline
bool row_extraction_kernel<T, Window>::covers(
	const std::array<index_array_type, 3> &first_voxels,
	std::int32_t count
) const noexcept
{
	// The first voxel is monotone along the run, so the boxes of its ends
	// bound every box of it. The cube |g| <= reach holds a box and its
	// mirror, and with taps - 1 guard planes a box that reaches x >= 0 lies
	// above x = -guard.
	const auto last = static_cast<std::size_t>(count - 1);
	bool result = m_is_guarded;
	for (const auto &axis : first_voxels)
	{
		const auto lowest = std::min<std::ptrdiff_t>(axis[0], axis[last]);
		const auto highest = std::max<std::ptrdiff_t>(axis[0], axis[last]);
		result = result &&
			lowest >= -m_reach && highest + m_taps - 1 <= m_reach;
	}
	return result;
}

template <typename T, typename Window>
inline
typename row_extraction_kernel<T, Window>::complex_type
row_extraction_kernel<T, Window>::gather_covered(
	std::ptrdiff_t sample,
	const voxel_type &first
) const noexcept
{
	const auto last = m_taps - 1;
	if (first[0] + last >= 0)
	{
		return gather_in_place(sample, first, 1, -1);
	}
	const auto folds = m_is_even &&
		first[0] <= -m_half_extent && -m_half_extent <= first[0] + last;
	return gather_in_place(
		sample,
		first,
		-1,
		folds ? -m_half_extent - first[0] : -1
	);
}

template <typename T, typename Window>
inline
typename row_extraction_kernel<T, Window>::complex_type
row_extraction_kernel<T, Window>::gather(
	std::ptrdiff_t sample,
	const voxel_type &first
) const noexcept
{
	const auto last = m_taps - 1;
	if (first[0] + last >= 0)
	{
		return m_volume->contains(first, m_taps)
			? gather_in_place(sample, first, 1, -1)
			: gather_each(sample, first);
	}

	const voxel_type mirrored = {{
		-(first[0] + last),
		-(first[1] + last),
		-(first[2] + last)
	}};
	return m_volume->contains(mirrored, m_taps)
		? gather_covered(sample, first)
		: gather_each(sample, first);
}

template <typename T, typename Window>
inline
typename row_extraction_kernel<T, Window>::complex_type
row_extraction_kernel<T, Window>::gather_in_place(
	std::ptrdiff_t sample,
	const voxel_type &first,
	std::ptrdiff_t direction,
	std::ptrdiff_t folded_tap
) const noexcept
{
	const auto stride = static_cast<std::ptrdiff_t>(chunk_size);
	const auto *windows_x = m_window_weights[0].data() + sample;
	const auto *windows_y = m_window_weights[1].data() + sample;
	const auto *windows_z = m_window_weights[2].data() + sample;
	const auto *origin = m_volume->get_origin();
	const auto row_stride = m_volume->get_row_stride();
	const auto plane_stride = m_volume->get_plane_stride();
	const auto row_step = direction * row_stride;
	const auto plane_step = direction * plane_stride;
	const auto *corner = origin + direction * (
		first[2] * plane_stride + first[1] * row_stride + first[0]
	);

	T real(0);
	T imaginary(0);
	for (std::ptrdiff_t tz = 0; tz < m_taps; ++tz)
	{
		const auto *plane = corner + tz * plane_step;
		const auto window_z = windows_z[tz * stride];
		for (std::ptrdiff_t ty = 0; ty < m_taps; ++ty)
		{
			const auto *voxels = plane + ty * row_step;
			const auto window = window_z * windows_y[ty * stride];
			T row_real(0);
			T row_imaginary(0);
			for (std::ptrdiff_t tx = 0; tx < m_taps; ++tx)
			{
				const auto weight = windows_x[tx * stride];
				const auto &voxel = voxels[direction * tx];
				row_real += weight * voxel.real();
				row_imaginary += weight * voxel.imag();
			}
			if (folded_tap >= 0)
			{
				// The tap read the plane N / 2 at (-g_y, -g_z), to be
				// conjugated; it reads the plane at (g_y, g_z) as it is.
				const auto weight = windows_x[folded_tap * stride];
				const auto &read = voxels[direction * folded_tap];
				const auto &stored = origin[
					(first[2] + tz) * plane_stride +
					(first[1] + ty) * row_stride +
					m_half_extent
				];
				row_real += weight * (stored.real() - read.real());
				row_imaginary += weight * (-stored.imag() - read.imag());
			}
			real += window * row_real;
			imaginary += window * row_imaginary;
		}
	}

	return complex_type(real, direction < 0 ? -imaginary : imaginary);
}

template <typename T, typename Window>
inline
typename row_extraction_kernel<T, Window>::complex_type
row_extraction_kernel<T, Window>::gather_each(
	std::ptrdiff_t sample,
	const voxel_type &first
) const noexcept
{
	const auto stride = static_cast<std::ptrdiff_t>(chunk_size);
	const auto *windows_x = m_window_weights[0].data() + sample;
	const auto *windows_y = m_window_weights[1].data() + sample;
	const auto *windows_z = m_window_weights[2].data() + sample;

	T real(0);
	T imaginary(0);
	for (std::ptrdiff_t tz = 0; tz < m_taps; ++tz)
	{
		const auto window_z = windows_z[tz * stride];
		for (std::ptrdiff_t ty = 0; ty < m_taps; ++ty)
		{
			const auto window = window_z * windows_y[ty * stride];
			T row_real(0);
			T row_imaginary(0);
			for (std::ptrdiff_t tx = 0; tx < m_taps; ++tx)
			{
				const auto weight = windows_x[tx * stride];
				const auto voxel = read({{
					first[0] + tx, first[1] + ty, first[2] + tz
				}});
				row_real += weight * voxel.real();
				row_imaginary += weight * voxel.imag();
			}
			real += window * row_real;
			imaginary += window * row_imaginary;
		}
	}
	return complex_type(real, imaginary);
}

template <typename T, typename Window>
inline
typename row_extraction_kernel<T, Window>::complex_type
row_extraction_kernel<T, Window>::read(const voxel_type &voxel) const noexcept
{
	const auto *origin = m_volume->get_origin();
	const auto row_stride = m_volume->get_row_stride();
	const auto plane_stride = m_volume->get_plane_stride();
	const auto at = [&] (const voxel_type &g)
	{
		return origin[g[2] * plane_stride + g[1] * row_stride + g[0]];
	};

	if (m_volume->contains(voxel, 1))
	{
		return at(voxel);
	}
	if (m_is_even && voxel[0] == -m_half_extent)
	{
		const voxel_type stored = {{ m_half_extent, voxel[1], voxel[2] }};
		return m_volume->contains(stored, 1) ? at(stored) : complex_type();
	}
	const voxel_type opposite = {{ -voxel[0], -voxel[1], -voxel[2] }};
	return m_volume->contains(opposite, 1)
		? std::conj(at(opposite))
		: complex_type();
}

} // namespace cpu
} // namespace rexlib
