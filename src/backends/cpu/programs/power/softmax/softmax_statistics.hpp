// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace cpu
{

/**
 * @brief What a softmax needs of a block to map its elements.
 *
 * It holds the largest element of the block and the divisor: the sum of the
 * exponentials of the elements of the block relative to the largest one.
 */
class softmax_statistics
{
public:
	/**
	 * @brief Construct the statistics of a block.
	 *
	 * @param largest The largest element.
	 * @param divisor The sum of the exponentials of the elements relative
	 * to the largest one.
	 */
	softmax_statistics(double largest, double divisor) noexcept;

	/**
	 * @brief Get the largest element.
	 *
	 * @return double The largest element.
	 */
	double get_largest() const noexcept;

	/**
	 * @brief Get the divisor.
	 *
	 * @return double The sum of the exponentials of the elements relative
	 * to the largest one.
	 */
	double get_divisor() const noexcept;

private:
	double m_largest;
	double m_divisor;
};

} // namespace cpu
} // namespace rexlib

#include "softmax_statistics.inl"
