// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace portable
{

/**
 * @brief What a softmax needs of a block to map its elements.
 *
 * Plain, so that a backend keeps one per block in a buffer of its own.
 *
 * @tparam T The type the input is computed in.
 */
template <typename T>
struct softmax_statistics
{
	/// The largest element of the block.
	T largest;

	/// The sum of the exponentials of the elements of the block relative
	/// to the largest one, or a NaN where the largest one is not finite.
	T divisor;
};

} // namespace portable
} // namespace rexlib
