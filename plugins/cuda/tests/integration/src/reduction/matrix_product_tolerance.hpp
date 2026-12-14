// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_lines.hpp"

#include "../differential/tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Make the tolerance of a matrix product.
 *
 * Each element of the output contracts a row of the left operand with a
 * column of the right one, as `vecdot` contracts a line, so
 * @ref measure_vecdot_distance bounds it from the line
 * @ref measure_matrix_product_lines measures: a product of complex
 * elements has the roundings of `vecdot`'s, conjugated or not.
 *
 * @param type The element type of the inputs and of the output.
 * @param form Which operands are matrices.
 * The CPU gives a zero sum's sign and the class of a complex product of
 * an infinity by the path Eigen takes for the size and the strides of the
 * operands, so the special values are unspecified.
 *
 * @return tolerance Exact for a type that is neither floating point nor
 * complex, whose products and sums wrap and are therefore exact in any
 * order; otherwise the distance of each element, with the special values
 * unspecified.
 */
tolerance make_matrix_product_tolerance(
	numerical_type type,
	matrix_product_form form
);

} // namespace cuda
} // namespace rexlib
