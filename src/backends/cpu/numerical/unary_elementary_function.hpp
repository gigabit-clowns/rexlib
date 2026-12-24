// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace cpu
{

/**
 * @brief Name an elementary function of one argument that is evaluated in
 * vector form.
 *
 * Each names the function of the C library it computes.
 *
 * @see resolve_run_function
 */
enum class unary_elementary_function
{
	exp,
	exp2,
	expm1,
	log,
	log2,
	log10,
	log1p,
	sin,
	cos,
	sinh,
	tanh,
	asin,
	acos,
	atan,
	asinh,
	acosh,
	atanh
};

} // namespace cpu
} // namespace rexlib
