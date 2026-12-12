// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Tag of an elementwise kernel that is handed no index.
 */
struct no_index_tag
{
	/// The number of indices the kernel is handed.
	static constexpr std::size_t count = 0;
};

/**
 * @brief Tag of an elementwise kernel that is handed the index of every
 * element within the core of the outputs.
 *
 * The index counts the positions along the core axes of the outputs in
 * row-major order, the last axis varying fastest, whatever order the
 * elements are visited in. It is the same at every position of the axes
 * before them, along which the operation repeats.
 */
struct core_index_tag
{
	/// The number of indices the kernel is handed.
	static constexpr std::size_t count = 1;
};

/**
 * @brief Tag of a reduction kernel that is handed the linear index of every
 * element within the reduced space.
 *
 * The index counts the positions along the reduced axes in row-major
 * order, the last axis varying fastest, whatever order the elements are
 * visited in.
 */
struct linear_index_tag
{
	/// The number of indices the kernel is handed.
	static constexpr std::size_t count = 1;
};

} // namespace cuda
} // namespace rexlib
