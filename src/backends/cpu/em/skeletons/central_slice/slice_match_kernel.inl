// SPDX-License-Identifier: GPL-3.0-only

#include "slice_match_kernel.hpp"

#include <rexlib/core/platform/assert.hpp>

#include <algorithm>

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
	, m_reader(image_core)
{
	REXLIB_ASSERT(image_core.get_extent(1) == extent / 2 + 1);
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
	const auto chunk_size = static_cast<std::int32_t>(chunk_type::size);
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
		const auto *image_row =
			m_reader.read(image, row, static_cast<std::size_t>(count));
		const auto *transfer_row = transfer + row * column_count;
		const auto *weight_row = weights.get_row(row);
		for (std::int32_t first = 0; first < count; first += chunk_size)
		{
			const auto size = std::min(chunk_size, count - first);
			chunk_type chunk;
			chunk.weigh(
				slice_row + first,
				image_row + first,
				transfer_row + first,
				weight_row + first,
				static_cast<std::size_t>(size)
			);
			power += sum_powers(chunk, size);

			for (std::size_t i = 0; i < shifts.size(); ++i)
			{
				const auto shift = shifts[i];
				const auto offset =
					i * column_count + static_cast<std::size_t>(first);
				add_chunk(
					chunk,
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
double slice_match_kernel<T>::sum_powers(
	const chunk_type &chunk,
	std::int32_t count
) noexcept
{
	const auto &powers = chunk.get_powers();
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
	const chunk_type &chunk,
	std::int32_t count,
	T y_real,
	T y_imaginary,
	T *sums_real,
	T *sums_imaginary
) noexcept
{
	const auto &real = chunk.get_real();
	const auto &imaginary = chunk.get_imaginary();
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
