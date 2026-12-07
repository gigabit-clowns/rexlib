// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <boost/math/constants/constants.hpp>

#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdlib>
#include <random>
#include <vector>

namespace rexlib
{
namespace test
{

/**
 * @brief The signed frequency of a stored row of a half spectrum of
 * @p extent samples.
 */
inline
std::ptrdiff_t matched_frequency_of(std::size_t row, std::size_t extent)
{
	const auto stored_row = static_cast<std::ptrdiff_t>(row);
	const auto n = static_cast<std::ptrdiff_t>(extent);
	return stored_row < (n + 1) / 2 ? stored_row : stored_row - n;
}

/**
 * @brief The shell of a frequency: its norm rounded to the nearest
 * integer, with halves up.
 */
inline
std::ptrdiff_t matched_shell_of(std::ptrdiff_t k_x, std::ptrdiff_t k_y)
{
	const auto norm = std::sqrt(static_cast<double>(k_x * k_x + k_y * k_y));
	return static_cast<std::ptrdiff_t>(std::floor(norm + 0.5));
}

/**
 * @brief The last shell whose radial weight is not 0, or -1.
 */
inline
std::ptrdiff_t matched_last_shell(const std::vector<double> &radial)
{
	std::ptrdiff_t last_shell = -1;
	for (std::size_t shell = 0; shell < radial.size(); ++shell)
	{
		if (radial[shell] != 0.0)
		{
			last_shell = static_cast<std::ptrdiff_t>(shell);
		}
	}
	return last_shell;
}

/**
 * @brief Whether a match reads a sample of a slice of @p extent samples.
 *
 * A match reads the samples up to the last shell whose radial weight is
 * not 0, apart from those at the Nyquist frequency of an even extent.
 */
inline
bool is_matched(
	std::size_t extent,
	const std::vector<double> &radial,
	std::size_t row,
	std::size_t column
)
{
	const auto half = static_cast<std::ptrdiff_t>(extent / 2);
	const auto k_x = static_cast<std::ptrdiff_t>(column);
	const auto k_y = matched_frequency_of(row, extent);
	if (extent % 2 == 0 && (k_x == half || std::abs(k_y) == half))
	{
		return false;
	}

	return matched_shell_of(k_x, k_y) <= matched_last_shell(radial);
}

/**
 * @brief The weight m r of a sample a match reads, of a slice of
 * @p extent samples.
 */
inline
double reference_match_weight(
	std::size_t extent,
	const std::vector<double> &radial,
	std::size_t row,
	std::size_t column
)
{
	const auto shell = matched_shell_of(
		static_cast<std::ptrdiff_t>(column),
		matched_frequency_of(row, extent)
	);
	const auto multiplicity = column == 0 ? 1.0 : 2.0;
	return multiplicity * radial[static_cast<std::size_t>(shell)];
}

/**
 * @brief The power of a match: the sum of m r c^2 |S|^2 over the samples
 * it reads.
 *
 * @param extent The extent n of the slice.
 * @param slice The slice S, n contiguous rows of n / 2 + 1 samples.
 * @param transfer The transfer c, laid out as the slice.
 * @param radial The radial weights r.
 */
inline
double reference_match_power(
	std::size_t extent,
	const std::vector<std::complex<double>> &slice,
	const std::vector<double> &transfer,
	const std::vector<double> &radial
)
{
	const auto column_count = extent / 2 + 1;
	double result = 0.0;
	for (std::size_t row = 0; row < extent; ++row)
	{
		for (std::size_t column = 0; column < column_count; ++column)
		{
			if (!is_matched(extent, radial, row, column))
			{
				continue;
			}

			const auto position = row * column_count + column;
			result +=
				reference_match_weight(extent, radial, row, column) *
				transfer[position] * transfer[position] *
				std::norm(slice[position]);
		}
	}
	return result;
}

/**
 * @brief The cross term of a match under a shift: the sum of
 * m r c Re(conj(S) X exp(2 pi i k . s / n)) over the samples it reads.
 *
 * @param extent The extent n of the slice.
 * @param slice The slice S, n contiguous rows of n / 2 + 1 samples.
 * @param image The image X, laid out as the slice.
 * @param transfer The transfer c, laid out as the slice.
 * @param radial The radial weights r.
 * @param x The shift s along x.
 * @param y The shift s along y.
 */
inline
double reference_match_cross(
	std::size_t extent,
	const std::vector<std::complex<double>> &slice,
	const std::vector<std::complex<double>> &image,
	const std::vector<double> &transfer,
	const std::vector<double> &radial,
	double x,
	double y
)
{
	using boost::math::double_constants::pi;

	const auto column_count = extent / 2 + 1;
	double result = 0.0;
	for (std::size_t row = 0; row < extent; ++row)
	{
		for (std::size_t column = 0; column < column_count; ++column)
		{
			if (!is_matched(extent, radial, row, column))
			{
				continue;
			}

			const auto position = row * column_count + column;
			const auto k_x = static_cast<double>(column);
			const auto k_y =
				static_cast<double>(matched_frequency_of(row, extent));
			const auto angle =
				2.0 * pi * (k_x * x + k_y * y) / static_cast<double>(extent);
			const auto product =
				std::conj(slice[position]) * image[position] *
				std::polar(1.0, angle);
			result +=
				reference_match_weight(extent, radial, row, column) *
				transfer[position] * product.real();
		}
	}
	return result;
}

/**
 * @brief Random complex samples with parts in [-1, 1).
 */
inline
std::vector<std::complex<double>> make_matched_samples(
	std::size_t sample_count,
	unsigned seed
)
{
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	std::vector<std::complex<double>> result(sample_count);
	for (auto &value : result)
	{
		const auto real = unit(engine);
		value = std::complex<double>(real, unit(engine));
	}
	return result;
}

/**
 * @brief Random real values in [-1, 1).
 */
inline
std::vector<double> make_matched_values(
	std::size_t value_count,
	unsigned seed
)
{
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	std::vector<double> result(value_count);
	for (auto &value : result)
	{
		value = unit(engine);
	}
	return result;
}

} // namespace test
} // namespace rexlib
