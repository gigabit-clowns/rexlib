// SPDX-License-Identifier: GPL-3.0-only

#include "prepared_slice_volume.hpp"

#include <rexlib/backends/portable/em/programs/projection/stored_voxel.hpp> // editorconfig-checker-disable-line

#include <cmath>
#include <cstdint>
#include <vector>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
prepared_slice_volume<T>::prepared_slice_volume(
	std::size_t extent,
	std::size_t guard
)
	: m_extent(extent)
	, m_half(static_cast<std::ptrdiff_t>(extent / 2))
	, m_guard(static_cast<std::ptrdiff_t>(guard))
	, m_width(m_half + 1 + 2 * m_guard)
	, m_height(2 * m_half + 1 + 2 * m_guard)
	, m_data(
		// Two parts per element, left undefined until the fill.
		new T[static_cast<std::size_t>(2 * m_height * m_height * m_width)]
	)
{
}

template <typename T>
inline
void prepared_slice_volume<T>::fill(
	const complex_type *volume,
	const std::array<std::ptrdiff_t, 3> &strides,
	const loop_schedule &schedule
)
{
	constexpr double two_pi = 6.283185307179586476925286766559;

	// The factors exp(2 pi i m / N) of an odd extent, from the turns in
	// [-1/2, 1/2) so that the angle is reduced before it rounds.
	std::vector<complex_type> phases;
	if (m_extent % 2 != 0)
	{
		phases.resize(m_extent);
		const auto n = static_cast<double>(m_extent);
		for (std::size_t m = 0; m < m_extent; ++m)
		{
			auto turns = static_cast<double>(m) / n;
			if (turns >= 0.5)
			{
				turns -= 1.0;
			}
			const auto angle = two_pi * turns;
			phases[m] = complex_type(
				static_cast<T>(std::cos(angle)),
				static_cast<T>(std::sin(angle))
			);
		}
	}

	auto *elements = reinterpret_cast<complex_type*>(m_data.get());
	const auto lowest = -m_half - m_guard;
	schedule.with_grain(1).run(
		static_cast<std::size_t>(m_height),
		[&] (std::size_t begin, std::size_t end)
		{
			for (auto plane = begin; plane < end; ++plane)
			{
				const auto z = static_cast<std::ptrdiff_t>(plane);
				for (std::ptrdiff_t y = 0; y < m_height; ++y)
				{
					fill_row(
						elements + (z * m_height + y) * m_width,
						volume,
						strides,
						phases.data(),
						lowest + y,
						lowest + z
					);
				}
			}
		}
	);
}

template <typename T>
inline
void prepared_slice_volume<T>::fill_row(
	complex_type *row,
	const complex_type *volume,
	const std::array<std::ptrdiff_t, 3> &strides,
	const complex_type *phases,
	std::ptrdiff_t g_y,
	std::ptrdiff_t g_z
) const noexcept
{
	const auto extent = static_cast<std::int32_t>(m_extent);
	const auto even = m_extent % 2 == 0;
	for (std::ptrdiff_t x = 0; x < m_width; ++x)
	{
		const auto g_x = x - m_guard;
		const auto voxel = portable::find_stored_voxel(
			extent,
			static_cast<std::int32_t>(g_x),
			static_cast<std::int32_t>(g_y),
			static_cast<std::int32_t>(g_z)
		);
		if (!voxel.present)
		{
			row[x] = complex_type();
			continue;
		}

		const auto &stored = volume[
			voxel.z * strides[0] + voxel.y * strides[1] + voxel.x * strides[2]
		];
		const auto real = stored.real();
		const auto imaginary = voxel.conjugated ? -stored.imag() : stored.imag();
		const auto sum = g_x + g_y + g_z;
		if (even)
		{
			const auto sign = (sum & 1) != 0 ? T(-1) : T(1);
			row[x] = complex_type(sign * real, sign * imaginary);
		}
		else
		{
			auto m = (sum * m_half) % extent;
			m = m < 0 ? m + extent : m;
			const auto &factor = phases[m];
			row[x] = complex_type(
				real * factor.real() - imaginary * factor.imag(),
				real * factor.imag() + imaginary * factor.real()
			);
		}
	}
}

template <typename T>
inline
std::size_t prepared_slice_volume<T>::get_extent() const noexcept
{
	return m_extent;
}

template <typename T>
inline
std::size_t prepared_slice_volume<T>::get_guard() const noexcept
{
	return static_cast<std::size_t>(m_guard);
}

template <typename T>
inline
const typename prepared_slice_volume<T>::complex_type*
prepared_slice_volume<T>::get_origin() const noexcept
{
	const auto *elements = reinterpret_cast<const complex_type*>(m_data.get());
	const auto centre = m_half + m_guard;
	return elements + (centre * m_height + centre) * m_width + m_guard;
}

template <typename T>
inline
std::ptrdiff_t prepared_slice_volume<T>::get_row_stride() const noexcept
{
	return m_width;
}

template <typename T>
inline
std::ptrdiff_t prepared_slice_volume<T>::get_plane_stride() const noexcept
{
	return m_width * m_height;
}

template <typename T>
inline
bool prepared_slice_volume<T>::contains(
	const std::array<std::ptrdiff_t, 3> &first,
	std::ptrdiff_t size
) const noexcept
{
	const auto highest = m_half + m_guard;
	const auto last_x = first[0] + size - 1;
	const auto last_y = first[1] + size - 1;
	const auto last_z = first[2] + size - 1;
	return
		(first[0] >= -m_guard) & (last_x <= highest) &
		(first[1] >= -highest) & (last_y <= highest) &
		(first[2] >= -highest) & (last_z <= highest);
}

} // namespace cpu
} // namespace rexlib
