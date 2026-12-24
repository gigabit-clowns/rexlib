// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace cpu
{

/**
 * @brief Name an elementary function of two arguments that is evaluated in
 * vector form.
 *
 * Each names the function of the C library it computes, and takes its
 * arguments in the same order.
 *
 * @see resolve_run_function
 */
enum class binary_elementary_function
{
	atan2,
	hypot
};

} // namespace cpu
} // namespace rexlib
