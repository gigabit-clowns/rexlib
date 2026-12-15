// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>

#include <core/ndarray/array_implementation.hpp>

namespace rexlib
{

/**
 * @brief Describe an array as the dispatcher describes an input now.
 *
 * @param array The array. It has to be initialized.
 * @return operand_descriptor Its descriptor, with the stamp of what its
 * memory contains and no memory resource.
 */
inline operand_descriptor describe_contents(const_array_ref array)
{
	operand_descriptor result(array.get_descriptor());
	result.set_content_stamp(
		array.get_implementation()->get_content_stamp_source()->get()
	);
	return result;
}

} // namespace rexlib
