// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace rexlib
{

class strided_layout;

namespace cuda
{

/**
 * @brief An array of some extents, and a view of it that a test works on.
 */
struct view_case
{
	std::string name;
	std::vector<std::size_t> extents;
	std::function<array(array&)> make_view;
};

/**
 * @brief Get the views tests run over: contiguous, strided, reversed,
 * offset, transposed, a scalar, empty, and more axes than a kernel walks.
 *
 * @return std::vector<view_case> The cases.
 */
std::vector<view_case> make_view_cases();

/**
 * @brief Describe a contiguous array.
 *
 * @param extents Its extents.
 * @param type Its element type.
 * @return array_descriptor The descriptor.
 */
array_descriptor make_descriptor(
	const std::vector<std::size_t> &extents,
	numerical_type type
);

/**
 * @brief List the elements of a buffer a layout reaches, in the order of
 * its axes, the last innermost: the order a contiguous copy holds them in.
 *
 * @param layout The layout.
 * @return std::vector<std::size_t> The positions in the buffer, in elements.
 */
std::vector<std::size_t> list_elements(const strided_layout &layout);

/**
 * @brief Mark the elements of a buffer a layout reaches.
 *
 * @param layout The layout.
 * @param count The number of elements of the buffer.
 * @return std::vector<bool> One mark per element of the buffer.
 */
std::vector<bool> mark_elements(
	const strided_layout &layout,
	std::size_t count
);

} // namespace cuda
} // namespace rexlib
