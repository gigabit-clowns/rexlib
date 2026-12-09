// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Where an operand lies: the layout of its view within a base
 * allocation, and the memory that holds the base.
 *
 * The view of an operand has its logical extents. The base is contiguous
 * and holds the view's elements and, for some layouts, others the view does
 * not reach.
 */
class operand_placement
{
public:
	/**
	 * @brief The layout of a view within its base.
	 */
	enum class layout
	{
		/// The whole base.
		contiguous,
		/// Every other element of a base twice as large on every axis.
		strided,
		/// Every axis reversed.
		reversed,
		/// Every second axis reversed, which no two axes can be merged
		/// across.
		alternating,
		/// The second of two copies along a new first axis of the base.
		offset,
		/// The axes of the base in reverse order.
		transposed,
		/// A base of extent 1 along the first axis of extent greater than
		/// 1, broadcast to it. Its elements repeat, so it is never written.
		broadcast,
	};

	/**
	 * @brief The memory that holds the base.
	 */
	enum class memory
	{
		/// The device memory of the context that runs the operation.
		device,
		/// The host memory of the context that runs the operation.
		host,
		/// Host memory of another context, which the one that runs the
		/// operation did not allocate.
		foreign_host,
	};

	/**
	 * @brief Construct a placement.
	 *
	 * @param layout_kind The layout of the view.
	 * @param memory_kind The memory of the base.
	 */
	operand_placement(layout layout_kind, memory memory_kind) noexcept;

	operand_placement(const operand_placement &other) = default;
	operand_placement(operand_placement &&other) noexcept = default;
	~operand_placement() = default;

	operand_placement& operator=(const operand_placement &other) = default;
	operand_placement& operator=(operand_placement &&other) noexcept =
		default;

	/**
	 * @brief Get the layout of the view.
	 *
	 * @return layout The layout.
	 */
	layout get_layout() const noexcept;

	/**
	 * @brief Get the memory of the base.
	 *
	 * @return memory The memory.
	 */
	memory get_memory() const noexcept;

	/**
	 * @brief Check whether the layout differs from a contiguous one for a
	 * view of some extents.
	 *
	 * A layout that would make the same view as a contiguous one, such as
	 * a reversed scalar, does not apply.
	 *
	 * @param extents The extents of the view.
	 * @return true The layout gives a view of its own.
	 * @return false The view would be contiguous, or the layout cannot make
	 * one.
	 */
	bool applies_to(span<const std::size_t> extents) const noexcept;

	/**
	 * @brief Get the extents of the base.
	 *
	 * @param extents The extents of the view.
	 * @return std::vector<std::size_t> The extents of the base.
	 */
	std::vector<std::size_t> get_base_extents(
		span<const std::size_t> extents
	) const;

	/**
	 * @brief Get the extents of the values that make up the view.
	 *
	 * They are those of the view, but for a broadcast view, whose values
	 * are those of its base.
	 *
	 * @param extents The extents of the view.
	 * @return std::vector<std::size_t> The extents of the values.
	 */
	std::vector<std::size_t> get_value_extents(
		span<const std::size_t> extents
	) const;

	/**
	 * @brief Make the view of a base.
	 *
	 * @param base The base, of the extents @ref get_base_extents gives.
	 * @param extents The extents of the view.
	 * @return array The view, which shares the storage of @p base.
	 */
	array make_view(array &base, span<const std::size_t> extents) const;

	/**
	 * @brief Make the view of a base that its values are written through.
	 *
	 * It is the view, but for a broadcast one, whose values are written
	 * through the whole base.
	 *
	 * @param base The base, of the extents @ref get_base_extents gives.
	 * @param extents The extents of the view.
	 * @return array The view, of the extents @ref get_value_extents gives.
	 */
	array make_value_view(array &base, span<const std::size_t> extents) const;

	/**
	 * @brief Describe the placement, as "strided in device memory".
	 *
	 * @return std::string The description.
	 */
	std::string describe() const;

private:
	layout m_layout;
	memory m_memory;
};

} // namespace cuda
} // namespace rexlib
