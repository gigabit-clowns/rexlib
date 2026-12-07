// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "batch_prefix.hpp"

#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The batch axes of the operands of a call, broadcast together.
 *
 * The trailing core axes of every operand are peeled off raw. The batch
 * axes left broadcast into the frame, and every operand is aligned to it.
 * A traversal of the frame may take its axes in groups: a joint layout over
 * some of the axes holds the strides of the operands along those alone.
 */
class batch_frame
{
public:
	/**
	 * @brief Broadcast the batch axes of the operands.
	 *
	 * @param layouts The layout of each operand.
	 * @param core_ranks The number of trailing core axes of each operand.
	 * At most three.
	 *
	 * @throws std::invalid_argument When an operand has fewer axes than its
	 * core.
	 * @throws broadcast_error When the batch axes do not broadcast together.
	 */
	batch_frame(
		span<const strided_layout> layouts,
		span<const std::size_t> core_ranks
	);

	/**
	 * @brief Get the number of axes of the frame.
	 *
	 * @return std::size_t The rank.
	 */
	std::size_t get_rank() const noexcept;

	/**
	 * @brief Get the extent of the frame along an axis.
	 *
	 * @param axis An axis of the frame.
	 * @return std::size_t The extent.
	 */
	std::size_t get_extent(std::size_t axis) const noexcept;

	/**
	 * @brief Get the number of operands.
	 *
	 * @return std::size_t The count.
	 */
	std::size_t get_operand_count() const noexcept;

	/**
	 * @brief Get an operand, aligned to the frame.
	 *
	 * @param operand Index of the operand.
	 * @return const batch_prefix& Its batch axes.
	 */
	const batch_prefix& get_operand(std::size_t operand) const noexcept;

	/**
	 * @brief Select the extents of the frame along some axes.
	 *
	 * @param axes Axes of the frame.
	 * @return std::vector<std::size_t> The extent along each, in the order
	 * of @p axes.
	 */
	std::vector<std::size_t> select_extents(
		span<const std::size_t> axes
	) const;

	/**
	 * @brief Add an operand to a joint layout over some axes, placed at its
	 * offset.
	 *
	 * @param builder The builder of the layout.
	 * @param operand Index of the operand.
	 * @param axes The axes of the frame the layout runs over.
	 */
	void add_operand(
		joint_layout_builder &builder,
		std::size_t operand,
		span<const std::size_t> axes
	) const;

	/**
	 * @brief Add an operand to a joint layout over some axes, with an
	 * offset of zero.
	 *
	 * The layout then displaces a pointer that another layout has placed.
	 *
	 * @param builder The builder of the layout.
	 * @param operand Index of the operand.
	 * @param axes The axes of the frame the layout runs over.
	 */
	void add_displacement(
		joint_layout_builder &builder,
		std::size_t operand,
		span<const std::size_t> axes
	) const;

private:
	std::vector<std::size_t> m_extents;
	std::vector<batch_prefix> m_operands;
};

} // namespace cpu
} // namespace rexlib
