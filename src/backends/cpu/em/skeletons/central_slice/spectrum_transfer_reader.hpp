// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "spectrum_transfer_table.hpp"

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Reads the transfer images of a call for one thread.
 *
 * A contiguous image is read where it is. Any other is copied into an
 * image of the reader, which it keeps until another element is read.
 *
 * @tparam T The real type of the images.
 */
template <typename T>
class spectrum_transfer_reader
{
public:
	/**
	 * @brief Construct a reader.
	 *
	 * @param table How the images are stored. The reader reads from it for
	 * as long as it is used.
	 */
	explicit spectrum_transfer_reader(const spectrum_transfer_table &table);

	/**
	 * @brief Read the image of an element.
	 *
	 * No sample outside the disc of the table is read.
	 *
	 * @param weights The image of the element, at its first sample.
	 * @param index The position of the element in the traversal of the
	 * layout of the elements.
	 * @return const T* The image, n contiguous rows of n / 2 + 1 values. It
	 * holds until the next read, and only the samples of the disc are
	 * those of the element.
	 */
	const T* read(const T *weights, std::size_t index);

private:
	void copy(const T *weights) noexcept;

	const spectrum_transfer_table *m_table;
	std::vector<T> m_image;
	bool m_holds_image;
	std::size_t m_index;
};

} // namespace cpu
} // namespace rexlib

#include "spectrum_transfer_reader.inl"
