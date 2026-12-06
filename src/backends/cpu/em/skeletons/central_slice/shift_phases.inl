// SPDX-License-Identifier: GPL-3.0-only

#include "shift_phases.hpp"

#include <backends/cpu/skeletons/fourier/axis_phase.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
shift_phases<T>::shift_phases(std::size_t extent)
	: m_extent(extent)
	, m_count(0)
	, m_factors(extent)
{
}

template <typename T>
inline
void shift_phases<T>::resize(std::size_t count)
{
	m_count = count;
	m_x.resize(count * 2 * (m_extent / 2 + 1));
	m_y.resize(count * 2 * m_extent);
}

template <typename T>
inline
void shift_phases<T>::set_shift(std::size_t index, double x, double y) noexcept
{
	const auto half_count = m_extent / 2 + 1;
	fill(m_x.data() + index * 2 * half_count, half_count, x);
	fill(m_y.data() + index * 2 * m_extent, m_extent, y);
}

template <typename T>
inline
std::size_t shift_phases<T>::get_count() const noexcept
{
	return m_count;
}

template <typename T>
inline
const T* shift_phases<T>::get_x_real(std::size_t index) const noexcept
{
	return m_x.data() + index * 2 * (m_extent / 2 + 1);
}

template <typename T>
inline
const T* shift_phases<T>::get_x_imaginary(std::size_t index) const noexcept
{
	return m_x.data() + (index * 2 + 1) * (m_extent / 2 + 1);
}

template <typename T>
inline
const T* shift_phases<T>::get_y_real(std::size_t index) const noexcept
{
	return m_y.data() + index * 2 * m_extent;
}

template <typename T>
inline
const T* shift_phases<T>::get_y_imaginary(std::size_t index) const noexcept
{
	return m_y.data() + (index * 2 + 1) * m_extent;
}

template <typename T>
inline
void shift_phases<T>::fill(T *parts, std::size_t count, double shift) noexcept
{
	fill_axis_phase(m_factors.data(), count, m_extent, shift);
	for (std::size_t j = 0; j < count; ++j)
	{
		parts[j] = m_factors[j].real();
		parts[count + j] = m_factors[j].imag();
	}
}

} // namespace cpu
} // namespace rexlib
