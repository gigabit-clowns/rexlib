// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The transfer image of the images whose transfer is 1.
 *
 * @tparam T The real type of the images.
 *
 * @see unit_transfer_reader
 */
template <typename T>
class unit_transfer_table
{
public:
	/**
	 * @brief Construct the table of a call.
	 *
	 * @param extent The extent n of a slice.
	 */
	explicit unit_transfer_table(std::size_t extent);

	/**
	 * @brief Get the image, that of every image of the call.
	 *
	 * @return const T* n contiguous rows of n / 2 + 1 ones.
	 */
	const T* get_image() const noexcept;

private:
	std::vector<T> m_image;
};

} // namespace cpu
} // namespace rexlib

#include "unit_transfer_table.inl"
