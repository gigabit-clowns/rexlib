// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/shape_rule/extent_domain.hpp>
#include <rexlib/core/operation/shape_rule/extent_pivot.hpp>
#include <rexlib/core/operation/shape_rule/extent_pivot_source.hpp>

#include <cstddef>

namespace rexlib
{

/**
 * @brief Type erased form of an extent_pivot.
 *
 * @see extent_pivot
 */
class extent_pivot_descriptor
{
public:
	/**
	 * @brief Construct an extent descriptor.
	 *
	 * @param source Where the value of the variable comes from.
	 * @param domain The extents the variable may take.
	 * @param upper_bound Index of the extent variable of the rule this one
	 * may not exceed. no_extent_bound when no variable bounds it.
	 */
	extent_pivot_descriptor(
		extent_pivot_source source,
		const extent_domain &domain,
		std::size_t upper_bound = no_extent_bound
	) noexcept;

	/**
	 * @brief Get where the value of the variable comes from.
	 *
	 * @return extent_pivot_source The source.
	 */
	extent_pivot_source get_source() const noexcept;

	/**
	 * @brief Get the extents the variable may take.
	 *
	 * @return const extent_domain& The domain.
	 */
	const extent_domain& get_domain() const noexcept;

	/**
	 * @brief Check whether another variable of the rule bounds this one.
	 *
	 * @return bool True if the variable may not exceed another.
	 */
	bool has_upper_bound() const noexcept;

	/**
	 * @brief Get the variable this one may not exceed.
	 *
	 * @return std::size_t The index of the variable in the rule.
	 * no_extent_bound when no variable bounds this one.
	 */
	std::size_t get_upper_bound() const noexcept;

private:
	extent_pivot_source m_source;
	extent_domain m_domain;
	std::size_t m_upper_bound;
};

} // namespace rexlib

#include "extent_pivot_descriptor.inl"
