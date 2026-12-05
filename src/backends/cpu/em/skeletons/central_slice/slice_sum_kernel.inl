// SPDX-License-Identifier: GPL-3.0-only

#include "slice_sum_kernel.hpp"

#include <backends/cpu/em/skeletons/central_slice/shell_weights.hpp>

#include <rexlib/core/platform/assert.hpp>

#include <algorithm>

namespace rexlib
{
namespace cpu
{

template <typename T, typename SampleWeight>
inline
slice_sum_kernel<T, SampleWeight>::slice_sum_kernel(
	std::size_t extent,
	const operand_core &image_core,
	const operand_core &radial_core
)
	: m_extent(extent)
	, m_row_stride(image_core.get_stride(0))
	, m_column_stride(image_core.get_stride(1))
	, m_radial_stride(radial_core.get_stride(0))
	, m_disc(extent, -1)
	, m_row(extent / 2 + 1)
{
}

template <typename T, typename SampleWeight>
inline
void slice_sum_kernel<T, SampleWeight>::add(
	const complex_type *image,
	const slice_state_type &state,
	const T *radial,
	const shift_phases<T> &phases,
	span<const std::size_t> shifts,
	span<const T> weights,
	std::size_t first_row,
	std::size_t last_row,
	summed_slice<T> &sum
)
{
	REXLIB_ASSERT(sum.get_extent() == m_extent);
	REXLIB_ASSERT(shifts.size() == weights.size());
	REXLIB_ASSERT(first_row <= last_row && last_row <= m_extent);

	const auto column_count = m_extent / 2 + 1;
	const auto last_shell =
		find_last_shell(radial, m_radial_stride, column_count);
	if (last_shell < 0 || shifts.empty())
	{
		return;
	}
	if (last_shell != m_disc.get_last_shell())
	{
		m_disc = slice_disc(m_extent, last_shell);
	}

	// A shell that weighs 0 within the disc takes the samples one by one.
	bool skips_shells = false;
	for (std::ptrdiff_t shell = 0; shell < last_shell; ++shell)
	{
		skips_shells = skips_shells || radial[shell * m_radial_stride] == T(0);
	}

	T weight(0);
	for (const auto shift_weight : weights)
	{
		weight += shift_weight;
	}

	const auto size = static_cast<std::int32_t>(chunk_size);
	for (auto row = first_row; row < last_row; ++row)
	{
		const auto count =
			static_cast<std::int32_t>(m_disc.get_column_count(row));
		if (count == 0)
		{
			continue;
		}

		const auto k_y = m_disc.get_frequency(row);
		const auto *samples = read_row(image, row, count);
		auto *numerator = sum.get_numerator() + row * column_count;
		auto *denominator = sum.get_denominator() + row * column_count;
		for (std::int32_t first = 0; first < count; first += size)
		{
			const auto length = std::min(size, count - first);
			chunk_type shell_weights;
			chunk_type numerator_weights;
			chunk_type counts;
			chunk_type real;
			chunk_type imaginary;
			chunk_type factors_real;
			chunk_type factors_imaginary;

			fill_shell_weights(
				radial,
				m_radial_stride,
				last_shell,
				k_y,
				static_cast<std::ptrdiff_t>(first),
				length,
				shell_weights.data()
			);
			SampleWeight::fill(
				state,
				static_cast<std::ptrdiff_t>(row),
				static_cast<double>(k_y),
				static_cast<std::ptrdiff_t>(first),
				static_cast<std::size_t>(length),
				numerator_weights.data(),
				counts.data()
			);
			weigh_chunk(
				samples + first,
				shell_weights,
				numerator_weights,
				length,
				real,
				imaginary
			);
			weigh_counts(shell_weights, weight, length, counts);

			factors_real.fill(T(0));
			factors_imaginary.fill(T(0));
			for (std::size_t i = 0; i < shifts.size(); ++i)
			{
				const auto shift = shifts[i];
				add_factors(
					phases.get_x_real(shift) + first,
					phases.get_x_imaginary(shift) + first,
					weights[i] * phases.get_y_real(shift)[row],
					weights[i] * phases.get_y_imaginary(shift)[row],
					length,
					factors_real,
					factors_imaginary
				);
			}
			multiply_chunk(
				factors_real, factors_imaginary, length, real, imaginary
			);

			if (skips_shells)
			{
				add_weighted_samples(
					shell_weights,
					real,
					imaginary,
					counts,
					length,
					numerator + first,
					denominator + first
				);
			}
			else
			{
				add_chunk(
					real,
					imaginary,
					counts,
					length,
					numerator + first,
					denominator + first
				);
			}
		}
	}
}

template <typename T, typename SampleWeight>
inline
const typename slice_sum_kernel<T, SampleWeight>::complex_type*
slice_sum_kernel<T, SampleWeight>::read_row(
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

template <typename T, typename SampleWeight>
inline
void slice_sum_kernel<T, SampleWeight>::weigh_chunk(
	const complex_type *samples,
	const chunk_type &radial,
	const chunk_type &numerator_weights,
	std::int32_t count,
	chunk_type &real,
	chunk_type &imaginary
) noexcept
{
	for (std::int32_t column = 0; column < count; ++column)
	{
		const auto scale = radial[column] * numerator_weights[column];
		real[column] = samples[column].real() * scale;
		imaginary[column] = samples[column].imag() * scale;
	}
}

template <typename T, typename SampleWeight>
inline
void slice_sum_kernel<T, SampleWeight>::add_factors(
	const T *x_real,
	const T *x_imaginary,
	T y_real,
	T y_imaginary,
	std::int32_t count,
	chunk_type &factors_real,
	chunk_type &factors_imaginary
) noexcept
{
	for (std::int32_t column = 0; column < count; ++column)
	{
		factors_real[column] +=
			y_real * x_real[column] - y_imaginary * x_imaginary[column];
		factors_imaginary[column] +=
			y_real * x_imaginary[column] + y_imaginary * x_real[column];
	}
}

template <typename T, typename SampleWeight>
inline
void slice_sum_kernel<T, SampleWeight>::multiply_chunk(
	const chunk_type &factors_real,
	const chunk_type &factors_imaginary,
	std::int32_t count,
	chunk_type &real,
	chunk_type &imaginary
) noexcept
{
	// A product of std::complex calls into the library for NaN operands,
	// so it is written out on the parts.
	for (std::int32_t column = 0; column < count; ++column)
	{
		const auto value_real = real[column];
		const auto value_imaginary = imaginary[column];
		real[column] =
			value_real * factors_real[column] -
			value_imaginary * factors_imaginary[column];
		imaginary[column] =
			value_real * factors_imaginary[column] +
			value_imaginary * factors_real[column];
	}
}

template <typename T, typename SampleWeight>
inline
void slice_sum_kernel<T, SampleWeight>::weigh_counts(
	const chunk_type &radial,
	T weight,
	std::int32_t count,
	chunk_type &counts
) noexcept
{
	for (std::int32_t column = 0; column < count; ++column)
	{
		counts[column] = weight * (radial[column] * counts[column]);
	}
}

template <typename T, typename SampleWeight>
inline
void slice_sum_kernel<T, SampleWeight>::add_chunk(
	const chunk_type &real,
	const chunk_type &imaginary,
	const chunk_type &counts,
	std::int32_t count,
	complex_type *numerator,
	T *denominator
) noexcept
{
	for (std::int32_t column = 0; column < count; ++column)
	{
		numerator[column] += complex_type(real[column], imaginary[column]);
		denominator[column] += counts[column];
	}
}

template <typename T, typename SampleWeight>
inline
void slice_sum_kernel<T, SampleWeight>::add_weighted_samples(
	const chunk_type &radial,
	const chunk_type &real,
	const chunk_type &imaginary,
	const chunk_type &counts,
	std::int32_t count,
	complex_type *numerator,
	T *denominator
) noexcept
{
	for (std::int32_t column = 0; column < count; ++column)
	{
		if (radial[column] != T(0))
		{
			numerator[column] +=
				complex_type(real[column], imaginary[column]);
			denominator[column] += counts[column];
		}
	}
}

} // namespace cpu
} // namespace rexlib
