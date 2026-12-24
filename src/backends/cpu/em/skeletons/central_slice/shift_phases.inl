// SPDX-License-Identifier: GPL-3.0-only

#include "shift_phases.hpp"

#include <backends/cpu/skeletons/fourier/axis_phase.hpp>

#include <rexlib/core/platform/assert.hpp>

#include <algorithm>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
shift_phases<T>::shift_phases(std::size_t extent)
	: m_sincos(resolve_run_function<double>(sincos_elementary_function()))
	, m_extent(extent)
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
void shift_phases<T>::sum_factors(
	span<const std::size_t> shifts,
	span<const T> weights,
	std::size_t row,
	std::size_t first_column,
	std::size_t count,
	T *real,
	T *imaginary
) const noexcept
{
	REXLIB_ASSERT(shifts.size() == weights.size());
	REXLIB_ASSERT(row < m_extent);
	REXLIB_ASSERT(first_column + count <= m_extent / 2 + 1);

	std::fill_n(real, count, T(0));
	std::fill_n(imaginary, count, T(0));
	for (std::size_t i = 0; i < shifts.size(); ++i)
	{
		const auto shift = shifts[i];
		const auto *x_real = get_x_real(shift) + first_column;
		const auto *x_imaginary = get_x_imaginary(shift) + first_column;
		const auto y_real = weights[i] * get_y_real(shift)[row];
		const auto y_imaginary = weights[i] * get_y_imaginary(shift)[row];
		for (std::size_t column = 0; column < count; ++column)
		{
			real[column] +=
				y_real * x_real[column] - y_imaginary * x_imaginary[column];
			imaginary[column] +=
				y_real * x_imaginary[column] + y_imaginary * x_real[column];
		}
	}
}

template <typename T>
inline
void shift_phases<T>::fill(T *parts, std::size_t count, double shift) noexcept
{
	fill_axis_phase(m_sincos, m_factors.data(), count, m_extent, shift);
	for (std::size_t j = 0; j < count; ++j)
	{
		parts[j] = m_factors[j].real();
		parts[count + j] = m_factors[j].imag();
	}
}

} // namespace cpu
} // namespace rexlib
