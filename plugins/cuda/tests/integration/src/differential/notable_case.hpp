// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "differential_case.hpp"
#include "tolerance.hpp"
#include "value_domain.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/span.hpp>

#include <memory>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Make the case that gives an operation every combination of the
 * notable values of its inputs.
 *
 * Each input lies along an axis of its own, with as many elements as its
 * domain holds notable values of its type, so the inputs broadcast to one
 * element per combination: extents `{3, 1}` and `{1, 5}` for inputs of
 * three and of five values. The outputs are those the operation deduces.
 *
 * Such a case is for placements that keep every element of an input: a
 * broadcast one would keep the first value only.
 *
 * @param operation The operation.
 * @param types The type of each input.
 * @param domains The notable domain of each input.
 * @param tolerances How closely each output must agree.
 * @return differential_case The case.
 * @throws std::invalid_argument If the counts do not match the operation's,
 * if a domain is not notable or holds no notable value of its type, if the
 * operation rejects the inputs, or if it does not deduce the type of every
 * output.
 */
differential_case make_notable_case(
	std::shared_ptr<const operation> operation,
	span<const numerical_type> types,
	std::vector<value_domain> domains,
	std::vector<tolerance> tolerances
);

} // namespace cuda
} // namespace rexlib
