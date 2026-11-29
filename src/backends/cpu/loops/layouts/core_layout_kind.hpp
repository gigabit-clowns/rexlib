// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/layouts/operand_core.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief How the axes of a core sit in memory.
 *
 * A vector has no major order of its own. A contiguous vector is as much a
 * contiguous row as a contiguous column, so it has a kind of its own that is
 * compatible with both orders.
 */
enum class core_layout_kind
{
	row_major_contiguous,
	column_major_contiguous,
	vector_contiguous,
	generic
};

/**
 * @brief Classify how the axes of a core sit in memory.
 *
 * The stride of an axis of one element does not count, since the axis is
 * never stepped. A matrix that is contiguous in both orders, as one of a
 * single row is, is classified as row-major.
 *
 * @param core The core, of one or two axes.
 * @return core_layout_kind The kind.
 */
core_layout_kind classify_core_layout(const operand_core &core) noexcept;

/**
 * @brief Check if a core of a kind can be read as a contiguous row-major
 * matrix.
 *
 * @param kind The kind.
 * @return bool True for a row-major contiguous matrix and for a contiguous
 * vector.
 */
bool is_row_major_compatible(core_layout_kind kind) noexcept;

/**
 * @brief Check if a core of a kind can be read as a contiguous column-major
 * matrix.
 *
 * @param kind The kind.
 * @return bool True for a column-major contiguous matrix and for a
 * contiguous vector.
 */
bool is_column_major_compatible(core_layout_kind kind) noexcept;

} // namespace cpu
} // namespace rexlib
