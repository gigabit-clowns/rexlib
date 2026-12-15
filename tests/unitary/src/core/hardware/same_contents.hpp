// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/content_stamp.hpp>

namespace rexlib
{

/**
 * @brief Check whether two stamps stand for the same known contents.
 *
 * A stamp has no comparison of its own: it is compared as the stamp of an
 * operand, here of two operands with nothing else to tell them apart.
 *
 * @param first One stamp.
 * @param second Another stamp.
 * @return true Both stand for the same contents, which are known.
 * @return false Anything else.
 */
inline bool same_contents(content_stamp first, content_stamp second) noexcept
{
	operand_descriptor one;
	one.set_content_stamp(first);
	operand_descriptor other;
	other.set_content_stamp(second);
	return one.has_contents_of(other);
}

} // namespace rexlib
