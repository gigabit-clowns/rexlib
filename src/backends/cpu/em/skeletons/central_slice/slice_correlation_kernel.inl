// SPDX-License-Identifier: GPL-3.0-only

#include "slice_correlation_kernel.hpp"

#include <rexlib/core/platform/assert.hpp>

#include <algorithm>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
slice_correlation_kernel<T>::slice_correlation_kernel(
	std::size_t extent,
	const operand_core &image_core
)
	: m_extent(extent)
	, m_reader(image_core)
	, m_shells(extent)
	, m_cross(extent / 2 + 1)
	, m_power(extent / 2 + 1)
{
	REXLIB_ASSERT(image_core.get_extent(1) == extent / 2 + 1);
}

template <typename T>
inline
void slice_correlation_kernel<T>::correlate(
	const complex_type *slice,
	const complex_type *image,
	const T *transfer,
	const slice_match_weights<T> &weights,
	const shift_phases<T> &phases,
	span<const std::size_t> shifts,
	span<const T> shift_weights,
	double *cross,
	double *power
)
{
	const auto &disc = weights.get_disc();
	REXLIB_ASSERT(disc.get_extent() == m_extent);
	REXLIB_ASSERT(shifts.size() == shift_weights.size());

	if (shifts.empty() || disc.get_last_shell() < 0)
	{
		return;
	}

	const auto shell_count =
		static_cast<std::size_t>(disc.get_last_shell()) + 1;
	std::fill_n(m_cross.begin(), shell_count, 0.0);
	std::fill_n(m_power.begin(), shell_count, 0.0);

	const auto column_count = m_extent / 2 + 1;
	const auto chunk_size = static_cast<std::int32_t>(chunk_type::size);
	for (std::size_t row = 0; row < m_extent; ++row)
	{
		const auto count =
			static_cast<std::int32_t>(disc.get_column_count(row));
		if (count == 0)
		{
			continue;
		}

		const auto *slice_row = slice + row * column_count;
		const auto *image_row =
			m_reader.read(image, row, static_cast<std::size_t>(count));
		const auto *transfer_row = transfer + row * column_count;
		const auto *weight_row = weights.get_row(row);
		const auto *shell_row = m_shells.get_row(row);
		for (std::int32_t first = 0; first < count; first += chunk_size)
		{
			const auto size = std::min(chunk_size, count - first);
			chunk_type chunk;
			value_array_type factors_real;
			value_array_type factors_imaginary;
			value_array_type products;
			chunk.weigh(
				slice_row + first,
				image_row + first,
				transfer_row + first,
				weight_row + first,
				static_cast<std::size_t>(size)
			);
			phases.sum_factors(
				shifts,
				shift_weights,
				row,
				static_cast<std::size_t>(first),
				static_cast<std::size_t>(size),
				factors_real.data(),
				factors_imaginary.data()
			);
			multiply_chunk(
				chunk, factors_real, factors_imaginary, size, products
			);
			add_chunk(products, chunk.get_powers(), shell_row + first, size);
		}
	}

	double weight = 0.0;
	for (const auto shift_weight : shift_weights)
	{
		weight += static_cast<double>(shift_weight);
	}
	for (std::size_t shell = 0; shell < shell_count; ++shell)
	{
		cross[shell] += m_cross[shell];
		power[shell] += weight * m_power[shell];
	}
}

template <typename T>
inline
void slice_correlation_kernel<T>::multiply_chunk(
	const chunk_type &chunk,
	const value_array_type &factors_real,
	const value_array_type &factors_imaginary,
	std::int32_t count,
	value_array_type &products
) noexcept
{
	const auto &real = chunk.get_real();
	const auto &imaginary = chunk.get_imaginary();
	for (std::int32_t column = 0; column < count; ++column)
	{
		products[column] =
			real[column] * factors_real[column] -
			imaginary[column] * factors_imaginary[column];
	}
}

template <typename T>
inline
void slice_correlation_kernel<T>::add_chunk(
	const value_array_type &products,
	const value_array_type &powers,
	const std::int32_t *shells,
	std::int32_t count
) noexcept
{
	auto *cross = m_cross.data();
	auto *power = m_power.data();
	for (std::int32_t column = 0; column < count; ++column)
	{
		const auto shell = static_cast<std::size_t>(shells[column]);
		cross[shell] += static_cast<double>(products[column]);
		power[shell] += static_cast<double>(powers[column]);
	}
}

} // namespace cpu
} // namespace rexlib
