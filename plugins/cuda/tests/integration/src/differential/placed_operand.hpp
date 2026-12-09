// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "operand_placement.hpp"

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{

class execution_context;

namespace cuda
{

/**
 * @brief An operand placed in memory: a contiguous base and a view of it.
 *
 * The base is built in host memory first, where the elements the view does
 * not reach are set to 77 converted to the element type (true for
 * booleans), and then copied into the memory its placement names.
 */
class placed_operand
{
public:
	/**
	 * @brief Place values.
	 *
	 * @param values The values, contiguous, in host memory of
	 * @p host_context, of the extents the placement's
	 * @ref operand_placement::get_value_extents gives.
	 * @param extents The extents of the view.
	 * @param placement Where the operand lies.
	 * @param context The context whose memory holds the base.
	 * @param host_context The context that builds the base, and whose host
	 * memory is the foreign host memory of @p context.
	 */
	placed_operand(
		const array &values,
		span<const std::size_t> extents,
		const operand_placement &placement,
		const execution_context &context,
		const execution_context &host_context
	);

	/**
	 * @brief Place an operand with no values, as an output is.
	 *
	 * Every element of the base is set as those the view does not reach.
	 *
	 * @param type The element type.
	 * @param extents The extents of the view.
	 * @param placement Where the operand lies.
	 * @param context The context whose memory holds the base.
	 * @param host_context The context that builds the base, and whose host
	 * memory is the foreign host memory of @p context.
	 */
	placed_operand(
		numerical_type type,
		span<const std::size_t> extents,
		const operand_placement &placement,
		const execution_context &context,
		const execution_context &host_context
	);

	/**
	 * @brief Take a contiguous array as the base and its own view.
	 *
	 * @param base The array, whose layout starts at the first element of
	 * its storage.
	 */
	explicit placed_operand(array base);

	placed_operand(const placed_operand &other) = delete;
	placed_operand(placed_operand &&other) noexcept = default;
	~placed_operand() = default;

	placed_operand& operator=(const placed_operand &other) = delete;
	placed_operand& operator=(placed_operand &&other) noexcept = default;

	/**
	 * @brief Get the view.
	 *
	 * @return array& The view.
	 */
	array& get_view() noexcept;

	/**
	 * @brief Get the view.
	 *
	 * @return const array& The view.
	 */
	const array& get_view() const noexcept;

	/**
	 * @brief Get the base.
	 *
	 * @return const array& The base.
	 */
	const array& get_base() const noexcept;

	/**
	 * @brief Read the bytes of the whole base.
	 *
	 * Waits for the commands that write the base.
	 *
	 * @param context The context that copies the base into its host memory
	 * to read it.
	 * @return std::vector<unsigned char> The bytes, in the order of the
	 * base.
	 */
	std::vector<unsigned char> read_base(
		const execution_context &context
	) const;

	/**
	 * @brief List the elements of the base the view reaches.
	 *
	 * @return std::vector<std::size_t> Their positions in the base, in
	 * elements, in the order of the view's axes, the last innermost.
	 */
	std::vector<std::size_t> list_view_positions() const;

private:
	array m_base;
	array m_view;
};

} // namespace cuda
} // namespace rexlib
