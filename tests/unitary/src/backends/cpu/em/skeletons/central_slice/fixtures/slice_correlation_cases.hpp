// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "slice_matching_cases.hpp"

#include <boost/math/constants/constants.hpp>

#include <array>
#include <complex>
#include <cstddef>
#include <vector>

namespace rexlib
{
namespace test
{

/**
 * @brief The cross sums of a correlation: per shell, the sum of
 * m r c Re(conj(S) X G) over the samples a match reads, G being the sum
 * over the shifts of their weight times exp(2 pi i k . s / n).
 *
 * @param extent The extent n of the slice.
 * @param slice The slice S, n contiguous rows of n / 2 + 1 samples.
 * @param image The image X, laid out as the slice.
 * @param transfer The transfer c, laid out as the slice.
 * @param radial The radial weights r.
 * @param shifts The shifts s, as (x, y).
 * @param shift_weights The weight of each shift.
 */
inline
std::vector<double> reference_shell_cross(
	std::size_t extent,
	const std::vector<std::complex<double>> &slice,
	const std::vector<std::complex<double>> &image,
	const std::vector<double> &transfer,
	const std::vector<double> &radial,
	const std::vector<std::array<double, 2>> &shifts,
	const std::vector<double> &shift_weights
)
{
	using boost::math::double_constants::pi;

	const auto column_count = extent / 2 + 1;
	std::vector<double> result(column_count, 0.0);
	for (std::size_t row = 0; row < extent; ++row)
	{
		for (std::size_t column = 0; column < column_count; ++column)
		{
			if (!is_matched(extent, radial, row, column))
			{
				continue;
			}

			const auto position = row * column_count + column;
			const auto k_x = static_cast<std::ptrdiff_t>(column);
			const auto k_y = matched_frequency_of(row, extent);
			std::complex<double> factor(0.0, 0.0);
			for (std::size_t i = 0; i < shifts.size(); ++i)
			{
				const auto angle =
					2.0 * pi * (
						static_cast<double>(k_x) * shifts[i][0] +
						static_cast<double>(k_y) * shifts[i][1]
					) / static_cast<double>(extent);
				factor += shift_weights[i] * std::polar(1.0, angle);
			}

			const auto product =
				std::conj(slice[position]) * image[position] * factor;
			const auto shell =
				static_cast<std::size_t>(matched_shell_of(k_x, k_y));
			result[shell] +=
				reference_match_weight(extent, radial, row, column) *
				transfer[position] * product.real();
		}
	}
	return result;
}

/**
 * @brief The power sums of a correlation: per shell, a weight times the
 * sum of m r c^2 |S|^2 over the samples a match reads.
 *
 * @param extent The extent n of the slice.
 * @param slice The slice S, n contiguous rows of n / 2 + 1 samples.
 * @param transfer The transfer c, laid out as the slice.
 * @param radial The radial weights r.
 * @param weight The weight.
 */
inline
std::vector<double> reference_shell_power(
	std::size_t extent,
	const std::vector<std::complex<double>> &slice,
	const std::vector<double> &transfer,
	const std::vector<double> &radial,
	double weight
)
{
	const auto column_count = extent / 2 + 1;
	std::vector<double> result(column_count, 0.0);
	for (std::size_t row = 0; row < extent; ++row)
	{
		for (std::size_t column = 0; column < column_count; ++column)
		{
			if (!is_matched(extent, radial, row, column))
			{
				continue;
			}

			const auto position = row * column_count + column;
			const auto shell = static_cast<std::size_t>(
				matched_shell_of(
					static_cast<std::ptrdiff_t>(column),
					matched_frequency_of(row, extent)
				)
			);
			result[shell] +=
				weight *
				reference_match_weight(extent, radial, row, column) *
				transfer[position] * transfer[position] *
				std::norm(slice[position]);
		}
	}
	return result;
}

} // namespace test
} // namespace rexlib
