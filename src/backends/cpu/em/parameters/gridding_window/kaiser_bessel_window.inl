// SPDX-License-Identifier: GPL-3.0-only

#include "kaiser_bessel_window.hpp"

#include <rexlib/em/parameters/gridding_window/make_kaiser_bessel_table.hpp> // editorconfig-checker-disable-line

#include <algorithm>
#include <array>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
kaiser_bessel_window<T>::kaiser_bessel_window(
	double half_width,
	double shape
)
	: m_half_width(static_cast<T>(half_width))
{
	const auto table = em::make_kaiser_bessel_table(half_width, shape);
	m_tap_count = static_cast<std::size_t>(table.get_tap_count());
	m_scale = static_cast<T>(table.get_scale());
	m_step_count = table.get_step_count();
	m_table.resize(table.get_values().size());
	std::transform(
		table.get_values().begin(),
		table.get_values().end(),
		m_table.begin(),
		[](double value) { return static_cast<T>(value); }
	);
}

template <typename T>
inline
std::size_t kaiser_bessel_window<T>::get_tap_count() const noexcept
{
	return m_tap_count;
}

template <typename T>
inline
T kaiser_bessel_window<T>::get_half_width() const noexcept
{
	return m_half_width;
}

template <typename T>
inline
double kaiser_bessel_window<T>::get_reach() const noexcept
{
	return static_cast<double>(m_tap_count) -
		static_cast<double>(m_half_width);
}

template <typename T>
inline
T kaiser_bessel_window<T>::evaluate(T distance) const noexcept
{
	return get_point_form().evaluate(distance);
}

template <typename T>
inline
portable::kaiser_bessel_window<T>
kaiser_bessel_window<T>::get_point_form() const noexcept
{
	return portable::kaiser_bessel_window<T>(
		m_table.data(),
		m_step_count,
		m_scale,
		m_half_width,
		static_cast<std::int32_t>(m_tap_count)
	);
}

template <typename T>
inline
void kaiser_bessel_window<T>::place(
	const T *coordinates,
	std::int32_t count,
	std::int32_t *first,
	T *weights,
	std::size_t weight_stride
) const noexcept
{
	// A local copy of the point form.
	const auto window = get_point_form();
	for (std::int32_t i = 0; i < count; ++i)
	{
		first[i] = window.get_first_voxel(coordinates[i]);
	}

	// Each block is computed into the stack, where the gather from the
	// table cannot alias the store, then copied out.
	std::array<T, block_size> block{};
	for (std::size_t tap = 0; tap < m_tap_count; ++tap)
	{
		auto *tap_weights = weights + tap * weight_stride;
		const auto offset = static_cast<std::int32_t>(tap);
		for (std::int32_t start = 0; start < count; start += block_size)
		{
			const auto length = std::min(
				count - start,
				static_cast<std::int32_t>(block_size)
			);
			for (std::int32_t i = 0; i < length; ++i)
			{
				const auto j = start + i;
				block[static_cast<std::size_t>(i)] =
					window.get_weight(first[j], offset, coordinates[j]);
			}
			std::copy(
				block.begin(),
				block.begin() + length,
				tap_weights + start
			);
		}
	}
}

} // namespace cpu
} // namespace rexlib
