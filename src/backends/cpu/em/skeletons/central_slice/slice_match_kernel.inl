// SPDX-License-Identifier: GPL-3.0-only

#include "slice_match_kernel.hpp"

#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <array>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
slice_match_kernel<T>::slice_match_kernel(
	std::size_t extent,
	const operand_core &image_core
)
	: m_extent(extent)
	, m_row_stride(image_core.get_stride(0))
	, m_column_stride(image_core.get_stride(1))
	, m_row(extent / 2 + 1)
{
}

template <typename T>
inline
double slice_match_kernel<T>::match(
	const complex_type *slice,
	const complex_type *image,
	const T *transfer,
	const slice_match_weights<T> &weights,
	const shift_phases<T> &phases,
	span<const std::size_t> shifts,
	double *cross
)
{
	const auto &disc = weights.get_disc();
	REXLIB_ASSERT(disc.get_extent() == m_extent);

	const auto column_count = m_extent / 2 + 1;
	const auto chunk_size =
		static_cast<std::int32_t>(detail::slice_match_chunk_size);
	m_sums_real.assign(shifts.size() * column_count, T(0));
	m_sums_imaginary.assign(shifts.size() * column_count, T(0));

	double power = 0.0;
	std::int32_t widest_count = 0;
	for (std::size_t row = 0; row < m_extent; ++row)
	{
		const auto count =
			static_cast<std::int32_t>(disc.get_column_count(row));
		if (count == 0)
		{
			continue;
		}

		widest_count = std::max(widest_count, count);
		const auto *slice_row = slice + row * column_count;
		const auto *image_row = read_row(image, row, count);
		const auto *transfer_row = transfer + row * column_count;
		const auto *weight_row = weights.get_row(row);
		for (std::int32_t first = 0; first < count; first += chunk_size)
		{
			const auto size = std::min(chunk_size, count - first);
			chunk_type real;
			chunk_type imaginary;
			power += weigh_chunk(
				slice_row + first,
				image_row + first,
				transfer_row + first,
				weight_row + first,
				size,
				real,
				imaginary
			);

			for (std::size_t i = 0; i < shifts.size(); ++i)
			{
				const auto shift = shifts[i];
				const auto offset =
					i * column_count + static_cast<std::size_t>(first);
				add_chunk(
					real,
					imaginary,
					size,
					phases.get_y_real(shift)[row],
					phases.get_y_imaginary(shift)[row],
					m_sums_real.data() + offset,
					m_sums_imaginary.data() + offset
				);
			}
		}
	}

	for (std::size_t i = 0; i < shifts.size(); ++i)
	{
		const auto shift = shifts[i];
		cross[i] = fold_columns(
			phases.get_x_real(shift),
			phases.get_x_imaginary(shift),
			m_sums_real.data() + i * column_count,
			m_sums_imaginary.data() + i * column_count,
			widest_count
		);
	}

	return power;
}

template <typename T>
inline
const typename slice_match_kernel<T>::complex_type*
slice_match_kernel<T>::read_row(
	const complex_type *image,
	std::size_t row,
	std::int32_t count
)
{
	const auto *samples =
		image + static_cast<std::ptrdiff_t>(row) * m_row_stride;
	if (m_column_stride == 1)
	{
		return samples;
	}

	for (std::int32_t column = 0; column < count; ++column)
	{
		m_row[column] = samples[column * m_column_stride];
	}
	return m_row.data();
}

template <typename T>
inline
double slice_match_kernel<T>::weigh_chunk(
	const complex_type *slice,
	const complex_type *image,
	const T *transfer,
	const T *weights,
	std::int32_t count,
	chunk_type &real,
	chunk_type &imaginary
) noexcept
{
	chunk_type powers;
	for (std::int32_t column = 0; column < count; ++column)
	{
		const auto slice_real = slice[column].real();
		const auto slice_imaginary = slice[column].imag();
		const auto image_real = image[column].real();
		const auto image_imaginary = image[column].imag();
		const auto weight = weights[column] * transfer[column];
		real[column] = weight * (
			slice_real * image_real + slice_imaginary * image_imaginary
		);
		imaginary[column] = weight * (
			slice_real * image_imaginary - slice_imaginary * image_real
		);
		powers[column] = weight * transfer[column] * (
			slice_real * slice_real + slice_imaginary * slice_imaginary
		);
	}

	double power = 0.0;
	for (std::int32_t column = 0; column < count; ++column)
	{
		power += static_cast<double>(powers[column]);
	}
	return power;
}

template <typename T>
inline
void slice_match_kernel<T>::add_chunk(
	const chunk_type &real,
	const chunk_type &imaginary,
	std::int32_t count,
	T y_real,
	T y_imaginary,
	T *sums_real,
	T *sums_imaginary
) noexcept
{
	for (std::int32_t column = 0; column < count; ++column)
	{
		sums_real[column] +=
			y_real * real[column] - y_imaginary * imaginary[column];
		sums_imaginary[column] +=
			y_real * imaginary[column] + y_imaginary * real[column];
	}
}

template <typename T>
inline
double slice_match_kernel<T>::fold_columns(
	const T *x_real,
	const T *x_imaginary,
	const T *sums_real,
	const T *sums_imaginary,
	std::int32_t count
) noexcept
{
	double sum = 0.0;
	for (std::int32_t column = 0; column < count; ++column)
	{
		sum +=
			static_cast<double>(x_real[column]) *
				static_cast<double>(sums_real[column]) -
			static_cast<double>(x_imaginary[column]) *
				static_cast<double>(sums_imaginary[column]);
	}
	return sum;
}

} // namespace cpu
} // namespace rexlib
