// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/operand_descriptor.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The plan of a program that reads the prepared forms of a volume
 * operand: its iteration, and the volume operand it was made for.
 *
 * @tparam Layout The planned iteration.
 */
template <typename Layout>
struct prepared_volume_plan
{
	/// The planned iteration.
	Layout layout;
	/// The descriptor of the volume operand, with no known contents.
	operand_descriptor volume;
};

} // namespace cpu
} // namespace rexlib
