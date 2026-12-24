// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "unit_transfer_table.hpp"

namespace rexlib
{
namespace cpu
{

/**
 * @brief Reads the transfer image of a call whose transfers are 1, for one
 * thread.
 *
 * @tparam T The real type of the images.
 */
template <typename T>
class unit_transfer_reader
{
public:
	/**
	 * @brief Construct a reader.
	 *
	 * @param table The table of the call. The reader reads from it for as
	 * long as it is used.
	 */
	explicit unit_transfer_reader(
		const unit_transfer_table<T> &table
	) noexcept;

	/**
	 * @brief Read the image of any image of the call.
	 *
	 * @return const T* The image, n contiguous rows of n / 2 + 1 values.
	 */
	const T* read() const noexcept;

private:
	const unit_transfer_table<T> *m_table;
};

} // namespace cpu
} // namespace rexlib

#include "unit_transfer_reader.inl"
