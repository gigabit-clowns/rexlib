// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <vector>

namespace rexlib
{

/**
 * @brief The raw, un-reordered core axes of one operand.
 *
 * Never merged into a batch joint_layout: a kernel receives it directly and
 * decides what to do with it (a GEMM/GEMV size and layout dispatch, a cross
 * product formula, a volume to insert into). Its rank is at most three.
 *
 * @see batched_core_layout_plan
 * @see slice_insertion_layout_plan
 */
class operand_core
{
public:
	operand_core() noexcept;

	operand_core(
		std::size_t rank,
		std::array<std::size_t, 3> extents,
		std::array<std::ptrdiff_t, 3> strides
	) noexcept;

	std::size_t get_rank() const noexcept;
	std::size_t get_extent(std::size_t axis) const noexcept;
	std::ptrdiff_t get_stride(std::size_t axis) const noexcept;

	/**
	 * @brief Get the extents of the axes, what make_operand_core takes.
	 *
	 * @return span<const std::size_t> One extent per axis. Valid while the
	 * core lives.
	 */
	span<const std::size_t> get_extents() const noexcept;

	/**
	 * @brief Get the strides of the axes, what make_operand_core takes.
	 *
	 * @return span<const std::ptrdiff_t> One stride per axis. Valid while
	 * the core lives.
	 */
	span<const std::ptrdiff_t> get_strides() const noexcept;

private:
	std::size_t m_rank;
	std::array<std::size_t, 3> m_extents;
	std::array<std::ptrdiff_t, 3> m_strides;
};

/**
 * @brief Make a core from the extents and the strides of its axes.
 *
 * @param extents The extents of the axes. At most three.
 * @param strides The strides of the axes, one per extent.
 * @return operand_core The core.
 */
/**
 * @brief Append the extents and the strides of a core to those of a list
 * of cores.
 *
 * @param core The core.
 * @param extents The extents of the cores of the list, to which those of
 * the core are appended.
 * @param strides The strides of the cores of the list, to which those of
 * the core are appended.
 */
void append_operand_core(
	const operand_core &core,
	std::vector<std::vector<std::size_t>> &extents,
	std::vector<std::vector<std::ptrdiff_t>> &strides
);

operand_core make_operand_core(
	span<const std::size_t> extents,
	span<const std::ptrdiff_t> strides
) noexcept;

/**
 * @brief Split the trailing axes of a layout off as a core, leaving the rest
 * as the batch prefix.
 *
 * @param layout The layout of the operand.
 * @param core_rank The number of trailing axes that are core. At most
 * three.
 * @param batch_extents Receives the extents of the other axes.
 * @param batch_strides Receives the strides of the other axes.
 * @return operand_core The core.
 *
 * @throws std::invalid_argument When the layout has fewer axes than the
 * core.
 */
operand_core split_trailing_core(
	const strided_layout &layout,
	std::size_t core_rank,
	std::vector<std::size_t> &batch_extents,
	std::vector<std::ptrdiff_t> &batch_strides
);

/**
 * @brief Read a vector core as a matrix of one column.
 *
 * The rows step as the vector does. The column axis has one element, so
 * it is never stepped, and its stride is one.
 *
 * @param vector_core The core, of one axis.
 * @return operand_core The core of extents {n, 1}.
 */
operand_core pad_as_column(const operand_core &vector_core) noexcept;

/**
 * @brief Read a vector core as a matrix of one row.
 *
 * The columns step as the vector does. The row axis has one element, so
 * it is never stepped, and its stride is one.
 *
 * @param vector_core The core, of one axis.
 * @return operand_core The core of extents {1, n}.
 */
operand_core pad_as_row(const operand_core &vector_core) noexcept;

} // namespace rexlib
