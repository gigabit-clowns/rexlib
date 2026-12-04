// SPDX-License-Identifier: GPL-3.0-only

#include "slice_match_kernel.hpp"

#include <rexlib/core/platform/assert.hpp>
#include <rexlib/core/platform/constexpr.hpp>

#include <algorithm>
#include <array>

namespace rexlib
{
namespace cpu
{

namespace detail
{

// Number of partial sums a row is folded into.
REXLIB_CONST_CONSTEXPR std::size_t slice_match_lane_count = 8;

} // namespace detail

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
	, m_real(extent / 2 + 1)
	, m_imaginary(extent / 2 + 1)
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
	std::fill_n(cross, shifts.size(), 0.0);
	double power = 0.0;
	for (std::size_t row = 0; row < m_extent; ++row)
	{
		const auto count =
			static_cast<std::int32_t>(disc.get_column_count(row));
		if (count == 0)
		{
			continue;
		}

		power += weigh_row(
			slice + row * column_count,
			read_row(image, row, count),
			transfer + row * column_count,
			weights.get_row(row),
			count
		);

		for (std::size_t i = 0; i < shifts.size(); ++i)
		{
			const auto shift = shifts[i];
			const auto sum = fold_row(
				phases.get_x_real(shift),
				phases.get_x_imaginary(shift),
				count
			);
			const auto y_real =
				static_cast<double>(phases.get_y_real(shift)[row]);
			const auto y_imaginary =
				static_cast<double>(phases.get_y_imaginary(shift)[row]);
			cross[i] += y_real * sum.real() - y_imaginary * sum.imag();
		}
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
double slice_match_kernel<T>::weigh_row(
	const complex_type *slice,
	const complex_type *image,
	const T *transfer,
	const T *weights,
	std::int32_t count
) noexcept
{
	using lanes_type = std::array<T, detail::slice_match_lane_count>;

	lanes_type real = {};
	lanes_type imaginary = {};
	lanes_type powers = {};
	const auto weigh = [&] (std::int32_t column, std::int32_t lane)
	{
		const auto slice_real = slice[column].real();
		const auto slice_imaginary = slice[column].imag();
		const auto image_real = image[column].real();
		const auto image_imaginary = image[column].imag();
		const auto weight = weights[column] * transfer[column];
		real[lane] = weight * (
			slice_real * image_real + slice_imaginary * image_imaginary
		);
		imaginary[lane] = weight * (
			slice_real * image_imaginary - slice_imaginary * image_real
		);
		powers[lane] += weight * transfer[column] * (
			slice_real * slice_real + slice_imaginary * slice_imaginary
		);
	};

	const auto width = static_cast<std::int32_t>(real.size());
	std::int32_t position = 0;
	for (; position + width <= count; position += width)
	{
		for (std::int32_t lane = 0; lane < width; ++lane)
		{
			weigh(position + lane, lane);
		}
		std::copy(real.begin(), real.end(), m_real.begin() + position);
		std::copy(
			imaginary.begin(),
			imaginary.end(),
			m_imaginary.begin() + position
		);
	}
	const auto rest = count - position;
	for (std::int32_t lane = 0; lane < rest; ++lane)
	{
		weigh(position + lane, lane);
	}
	std::copy_n(real.begin(), rest, m_real.begin() + position);
	std::copy_n(imaginary.begin(), rest, m_imaginary.begin() + position);

	double power = 0.0;
	for (const auto lane : powers)
	{
		power += static_cast<double>(lane);
	}
	return power;
}

template <typename T>
inline
std::complex<double> slice_match_kernel<T>::fold_row(
	const T *x_real,
	const T *x_imaginary,
	std::int32_t count
) const noexcept
{
	using lanes_type = std::array<T, detail::slice_match_lane_count>;

	const auto *sample_real = m_real.data();
	const auto *sample_imaginary = m_imaginary.data();
	lanes_type real = {};
	lanes_type imaginary = {};
	const auto fold = [&] (std::int32_t column, std::int32_t lane)
	{
		real[lane] +=
			sample_real[column] * x_real[column] -
			sample_imaginary[column] * x_imaginary[column];
		imaginary[lane] +=
			sample_real[column] * x_imaginary[column] +
			sample_imaginary[column] * x_real[column];
	};

	const auto width = static_cast<std::int32_t>(real.size());
	std::int32_t position = 0;
	for (; position + width <= count; position += width)
	{
		for (std::int32_t lane = 0; lane < width; ++lane)
		{
			fold(position + lane, lane);
		}
	}
	for (std::int32_t lane = 0; position + lane < count; ++lane)
	{
		fold(position + lane, lane);
	}

	std::complex<double> sum;
	for (std::size_t lane = 0; lane < real.size(); ++lane)
	{
		sum += std::complex<double>(
			static_cast<double>(real[lane]),
			static_cast<double>(imaginary[lane])
		);
	}
	return sum;
}

} // namespace cpu
} // namespace rexlib
