// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace rexlib
{

class slice_insertion_layout_plan;

namespace cuda
{

/**
 * @brief The groups of batch axes of an insertion, as its plan splits
 * them.
 */
enum class insertion_group
{
	/// The kept axes: one pair of accumulators each.
	kept = 0,
	/// The slices of a pair of accumulators: a transform each.
	slice = 1,
	/// The images of a slice.
	image = 2,
	/// The shifts of an image.
	shift = 3
};

/**
 * @brief The offsets of an insertion's operands at every element of each
 * group of its plan, in elements, for a kernel to add one row of each.
 *
 * A row of the kept group holds the offset of every input and then of
 * every output; a row of another group, the displacement of every input.
 * The offsets of an input at a slice, an image and a shift are the sum of
 * the four rows, as the CPU's cursors add them. The rows of a group follow
 * its layout's order.
 */
class slice_insertion_offsets
{
public:
	/**
	 * @brief Walk the groups of a plan.
	 *
	 * @param plan The plan.
	 * @param input_count The number of inputs of the insertion.
	 * @param output_count The number of outputs: 2.
	 */
	slice_insertion_offsets(
		const slice_insertion_layout_plan &plan,
		std::size_t input_count,
		std::size_t output_count
	);

	/**
	 * @brief Get every offset, the rows of the kept group first and then
	 * those of the slices, the images and the shifts.
	 *
	 * @return span<const std::int64_t> The offsets.
	 */
	span<const std::int64_t> get_values() const noexcept;

	/**
	 * @brief Get where the rows of a group start among the values.
	 *
	 * @param group The group.
	 * @return std::size_t The index of its first offset.
	 */
	std::size_t get_start(insertion_group group) const noexcept;

	/**
	 * @brief Get the number of offsets in a row of a group.
	 *
	 * @param group The group.
	 * @return std::size_t The inputs and, for the kept group, the outputs.
	 */
	std::size_t get_width(insertion_group group) const noexcept;

	/**
	 * @brief Get the number of rows of a group.
	 *
	 * @param group The group.
	 * @return std::size_t Its element count, as the plan counts it.
	 */
	std::size_t get_count(insertion_group group) const noexcept;

private:
	std::vector<std::int64_t> m_values;
	std::size_t m_starts[4];
	std::size_t m_widths[4];
	std::size_t m_counts[4];
};

} // namespace cuda
} // namespace rexlib
