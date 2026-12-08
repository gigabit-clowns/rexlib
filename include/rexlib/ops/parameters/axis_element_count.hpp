// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "axis_list.hpp"

#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

#include <cstddef>

namespace rexlib
{
namespace ops
{

/**
 * @brief The axes an operation acts along, and the number of elements it
 * keeps along them.
 *
 * Whether the values are admissible is for the shape rule of the operation
 * to decide.
 */
class axis_element_count
{
public:
	/**
	 * @brief Construct the parameters.
	 *
	 * @param axes The axes the operation acts along.
	 * @param count The number of elements kept along them.
	 */
	REXLIB_API
	axis_element_count(axis_list axes, std::size_t count) noexcept;

	/**
	 * @brief Get the axes the operation acts along.
	 *
	 * @return span<const std::size_t> The axes, in the order given.
	 */
	REXLIB_API
	span<const std::size_t> get_axes() const noexcept;

	/**
	 * @brief Get the number of elements kept along the axes.
	 *
	 * @return std::size_t The number of elements.
	 */
	REXLIB_API
	std::size_t get_count() const noexcept;

private:
	axis_list m_axes;
	std::size_t m_count;
};

} // namespace ops
} // namespace rexlib
