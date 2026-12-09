// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{
namespace cuda
{

class kernel_layout;

/**
 * @brief Copy every element of a layout of two operands of one element type
 * on the host, from the second operand to the first.
 *
 * Each element is moved as bytes. Where both operands are dense along the
 * innermost axis, a run along it is moved at once. A destination that is
 * exactly its source is left as it is; any other overlap is not supported.
 *
 * @param layout The layout: the destination, then the source.
 * @param element_size The size in bytes of the elements.
 * @param destination The start of the destination's buffer.
 * @param source The start of the source's buffer.
 */
void copy_on_host(
	const kernel_layout &layout,
	std::size_t element_size,
	void *destination,
	const void *source
) noexcept;

} // namespace cuda
} // namespace rexlib
