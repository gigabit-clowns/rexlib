// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/layouts/operand_core.hpp>

#include <complex>
#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Reads the rows of images as contiguous samples.
 *
 * A row whose columns are contiguous is read where it is. Any other row
 * is copied.
 *
 * @tparam T The real type of the images.
 */
template <typename T>
class slice_row_reader
{
public:
	using complex_type = std::complex<T>;

	/**
	 * @brief Construct a reader.
	 *
	 * @param image_core The core of the images, of extents
	 * (n, n / 2 + 1).
	 */
	explicit slice_row_reader(const operand_core &image_core);

	/**
	 * @brief Read the first samples of a row of an image.
	 *
	 * No other sample of the image is read.
	 *
	 * @param image The image, at its first sample.
	 * @param row The row.
	 * @param count The number of samples, at most n / 2 + 1.
	 * @return const complex_type* The samples, contiguous. They are valid
	 * until the next read.
	 */
	const complex_type* read(
		const complex_type *image,
		std::size_t row,
		std::size_t count
	);

private:
	std::ptrdiff_t m_row_stride;
	std::ptrdiff_t m_column_stride;
	std::vector<complex_type> m_row;
};

} // namespace cpu
} // namespace rexlib

#include "slice_row_reader.inl"
