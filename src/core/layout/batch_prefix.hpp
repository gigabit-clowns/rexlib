// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "operand_core.hpp"

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{

/**
 * @brief The batch axes of one operand, aligned to a frame.
 *
 * The batch axes of an operand are those before its trailing core axes. A
 * frame is the batch axes of several operands broadcast together. An
 * aligned operand has one extent and one stride per axis of the frame: an
 * extent of one and a stride of zero along an axis it lacks.
 *
 * @see batch_frame
 */
class batch_prefix
{
public:
	/**
	 * @brief Construct the batch axes of an operand.
	 *
	 * @param core The core of the operand.
	 * @param extents The extent of the operand itself along each axis of
	 * the frame.
	 * @param strides The stride of the operand along each axis of the
	 * frame, in elements.
	 * @param offset The offset of the operand, in elements.
	 */
	batch_prefix(
		const operand_core &core,
		std::vector<std::size_t> extents,
		std::vector<std::ptrdiff_t> strides,
		std::ptrdiff_t offset
	);

	/**
	 * @brief Get the core of the operand.
	 *
	 * @return const operand_core& The core.
	 */
	const operand_core& get_core() const noexcept;

	/**
	 * @brief Get the offset of the operand.
	 *
	 * @return std::ptrdiff_t The offset, in elements.
	 */
	std::ptrdiff_t get_offset() const noexcept;

	/**
	 * @brief Get the extent of the operand itself along an axis.
	 *
	 * @param axis An axis of the frame.
	 * @return std::size_t The extent: 1 where it broadcasts.
	 */
	std::size_t get_extent(std::size_t axis) const noexcept;

	/**
	 * @brief Check whether the operand itself has more than one position
	 * along an axis.
	 *
	 * @param axis An axis of the frame.
	 * @return bool True when its extent along the axis is above one.
	 */
	bool spans(std::size_t axis) const noexcept;

	/**
	 * @brief Check whether the operand has another element at each position
	 * along an axis.
	 *
	 * An operand that spans an axis with a stride of zero repeats one
	 * element along it.
	 *
	 * @param axis An axis of the frame.
	 * @return bool True when it spans the axis with a stride that is not
	 * zero.
	 */
	bool steps(std::size_t axis) const noexcept;

	/**
	 * @brief Select the strides of the operand along some axes.
	 *
	 * @param axes Axes of the frame.
	 * @return std::vector<std::ptrdiff_t> The stride along each, in the
	 * order of @p axes.
	 */
	std::vector<std::ptrdiff_t> select_strides(
		span<const std::size_t> axes
	) const;

private:
	operand_core m_core;
	std::vector<std::size_t> m_extents;
	std::vector<std::ptrdiff_t> m_strides;
	std::ptrdiff_t m_offset;
};

} // namespace rexlib
