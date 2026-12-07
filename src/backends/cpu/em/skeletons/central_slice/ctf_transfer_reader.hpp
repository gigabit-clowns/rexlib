// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "ctf_transfer_table.hpp"

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Reads the CTF images of a call for one thread.
 *
 * The reader gives the images of the table when the table holds them.
 * Otherwise it evaluates the image of an element into an image of its
 * own, which it keeps until another element is read.
 *
 * @tparam T The real type of the images.
 */
template <typename T>
class ctf_transfer_reader
{
public:
	/**
	 * @brief Construct a reader.
	 *
	 * @param table The table of the call. The reader reads from it for as
	 * long as it is used.
	 */
	explicit ctf_transfer_reader(const ctf_transfer_table<T> &table);

	/**
	 * @brief Read the image of an element.
	 *
	 * @param ctf The four CTF parameters of the element.
	 * @param index The position of the element in the traversal of the
	 * layout of the elements of the table.
	 * @return const T* The image, n contiguous rows of n / 2 + 1 values.
	 * It holds until the next read.
	 */
	const T* read(const T *ctf, std::size_t index);

private:
	const ctf_transfer_table<T> *m_table;
	std::vector<T> m_image;
	bool m_holds_image;
	std::size_t m_index;
};

} // namespace cpu
} // namespace rexlib

#include "ctf_transfer_reader.inl"
