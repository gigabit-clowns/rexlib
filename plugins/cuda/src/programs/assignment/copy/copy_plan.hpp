// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../loops/kernel_layout.hpp"

#include <rexlib/core/hardware/program_scratch_requirement.hpp>

#include <cstddef>
#include <optional>
#include <vector>

namespace rexlib
{

class operand_descriptor;

namespace cuda
{

/**
 * @brief How a copy moves its elements.
 */
enum class copy_strategy
{
	/// There are no elements.
	nothing,

	/// One transfer of the driver: the same type, both sides dense.
	memory_copy,

	/// One host step: the same type, both sides in host memory and one of
	/// them out of the device's reach.
	host_copy,

	/// The copy kernel, which also converts. A side out of the device's
	/// reach is staged through dense page locked memory by a host step: a
	/// source gathered into it before, a destination scattered from it
	/// after.
	kernel,
};

/**
 * @brief What a copy does, settled from its operands before any buffer is
 * known.
 *
 * The layouts walk the destination first, so that it decides the order. A
 * staged side is laid out densely in that order in its scratch buffer, in
 * its own element type: the source's scratch comes first.
 */
class copy_plan
{
public:
	/**
	 * @brief Plan a copy.
	 *
	 * @param destination The destination's descriptor.
	 * @param source The source's descriptor. Broadcasts to the destination.
	 */
	copy_plan(
		const operand_descriptor &destination,
		const operand_descriptor &source
	);

	/**
	 * @brief Get how the copy moves its elements.
	 *
	 * @return copy_strategy The strategy.
	 */
	copy_strategy get_strategy() const noexcept;

	/**
	 * @brief Get the walk over the destination and the source as they are.
	 *
	 * @return const kernel_layout& The layout, destination first.
	 */
	const kernel_layout& get_layout() const noexcept;

	/**
	 * @brief Get the size in bytes of an element of the destination.
	 *
	 * @return std::size_t The size.
	 */
	std::size_t get_destination_element_size() const noexcept;

	/**
	 * @brief Get the size in bytes of an element of the source.
	 *
	 * @return std::size_t The size.
	 */
	std::size_t get_source_element_size() const noexcept;

	/**
	 * @brief Tell whether the source is gathered into scratch before the
	 * kernel.
	 *
	 * @return bool True if it is.
	 */
	bool stages_source() const noexcept;

	/**
	 * @brief Tell whether the destination is scattered from scratch after the
	 * kernel.
	 *
	 * @return bool True if it is.
	 */
	bool stages_destination() const noexcept;

	/**
	 * @brief Get the walk the kernel copies over: each side as it is, or its
	 * scratch where it is staged.
	 *
	 * @return const kernel_layout& The layout, destination first.
	 * @throws std::logic_error Unless the strategy is
	 * @ref copy_strategy::kernel.
	 */
	const kernel_layout& get_kernel_layout() const;

	/**
	 * @brief Get the walk that gathers the source into its scratch.
	 *
	 * @return const kernel_layout& The layout: the scratch, then the source.
	 * @throws std::logic_error Unless @ref stages_source is true.
	 */
	const kernel_layout& get_gather_layout() const;

	/**
	 * @brief Get the walk that scatters the destination from its scratch.
	 *
	 * @return const kernel_layout& The layout: the destination, then the
	 * scratch.
	 * @throws std::logic_error Unless @ref stages_destination is true.
	 */
	const kernel_layout& get_scatter_layout() const;

	/**
	 * @brief Get the scratch the copy needs: the source's, then the
	 * destination's, for those that are staged.
	 *
	 * @return const std::vector<program_scratch_requirement>& The
	 * requirements, in page locked host memory.
	 */
	const std::vector<program_scratch_requirement>&
	get_scratch_requirements() const noexcept;

private:
	kernel_layout m_layout;
	std::size_t m_destination_element_size;
	std::size_t m_source_element_size;
	copy_strategy m_strategy;
	std::optional<kernel_layout> m_kernel_layout;
	std::optional<kernel_layout> m_gather_layout;
	std::optional<kernel_layout> m_scatter_layout;
	std::vector<program_scratch_requirement> m_scratch_requirements;

	void plan_kernel(bool destination_host_only, bool source_host_only);
};

} // namespace cuda
} // namespace rexlib
