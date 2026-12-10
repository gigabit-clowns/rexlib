// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operand_specification.hpp>

#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

namespace rexlib
{

class operation;

/**
 * @brief Resolve the output operands of an operation from its inputs and the
 * outputs supplied in advance, running its signature once.
 *
 * Every argument check of an operation lives in its signature, so resolving
 * the operands through it is what makes every backend reject the same
 * arguments with the same error.
 *
 * The counts are checked first, so the signature is only ever handed as many
 * operands as it takes. When every output is supplied, the signature accepts
 * or rejects them. Otherwise it deduces the outputs, and accepts those that
 * were supplied, if any: what it deduces it admits.
 *
 * @param operation The operation whose signature decides.
 * @param supplied_outputs One entry per output: the output supplied in
 * advance, or null for an output to deduce.
 * @param inputs The input operands.
 * @param outputs Output buffer, one entry per output: the output as
 * supplied, or as deduced.
 *
 * @pre @p outputs has as many entries as @p supplied_outputs.
 * @throws std::invalid_argument When the number of operands is not the
 * operation's, when the signature does not admit them, or when the inputs
 * do not determine the data type of an output to deduce.
 * @throws std::out_of_range When the signature names an axis beyond the rank
 * of the operands.
 */
REXLIB_API
void resolve_operands(
	const operation &operation,
	span<const operand_specification* const> supplied_outputs,
	span<const operand_specification> inputs,
	span<operand_specification> outputs
);

} // namespace rexlib
