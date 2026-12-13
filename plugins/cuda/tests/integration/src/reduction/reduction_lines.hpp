// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief What the bound of a reduction needs to know of the elements it
 * folds into one element of its output.
 *
 * Each figure is kept per component: the real part, then the imaginary
 * part, which is 0 for a real type. Only finite components enter the
 * magnitude and the sum.
 */
struct reduction_line
{
	/// The number of elements folded.
	std::uint64_t count = 0;

	/// The sum of the moduli of the finite components, in double.
	std::array<double, 2> magnitudes = {};

	/// The sum of the finite components, in double.
	std::array<double, 2> sums = {};
	/// The sum of the squares of the finite components, in double: the
	/// square of the Euclidean norm of the line, part by part.
	std::array<double, 2> squares = {};

	/// Whether every finite component is a whole number.
	std::array<bool, 2> are_whole = { true, true };
};

/**
 * @brief What the bound of a product needs to know of the elements it
 * folds into one element of its output.
 *
 * A product's error is relative to the product, as long as no partial
 * product overflows or underflows, and a partial product in any order is
 * the product of some of the elements: no larger than the product of all
 * those whose modulus exceeds one, and no smaller than the product of all
 * those below one. So both are kept, as base-2 logarithms that cannot
 * overflow.
 */
struct product_line
{
	/// The number of elements folded.
	std::uint64_t count = 0;

	/// The sum of the base-2 logarithms of the finite, nonzero moduli.
	double log2_modulus = 0.0;

	/// The same sum over the moduli larger than one.
	double log2_largest = 0.0;

	/// The same sum over the moduli smaller than one, so at most zero.
	double log2_smallest = 0.0;

	/// Whether some element is zero.
	bool has_zero = false;

	/// Whether some element has a part that is a NaN or an infinity.
	bool has_non_finite = false;
};

/**
 * @brief What the bound of a logarithm of a sum of exponentials needs to
 * know of the elements it folds into one element of its output.
 *
 * Over the finite elements, with `M` the largest of them, it holds `L`, the
 * sum of `exp(x − M)`, and the spread, the sum of `exp(x − M)·(M − x)`:
 * an element's exponential is taken of a difference that rounds by its
 * distance from the largest, which the spread weighs by its share. Both
 * are measured in one pass, rescaled whenever a larger element comes.
 */
struct logsumexp_line
{
	/// The number of elements folded.
	std::uint64_t count = 0;
	/// The number of finite elements.
	std::uint64_t finite_count = 0;
	/// Whether some element is a NaN.
	bool has_nan = false;
	/// Whether some element is +inf.
	bool has_positive_infinity = false;
	/// The largest finite element, or -inf where there is none.
	double largest = -std::numeric_limits<double>::infinity();
	/// The sum of the exponentials of the finite elements relative to the
	/// largest one, at least 1 where there is one.
	double total = 0.0;
	/// The sum of the same exponentials, each times its element's distance
	/// below the largest.
	double spread = 0.0;
};

/// An element of an array, and the line a reduction folds it into.
struct line_element
{
	/// The line, in row-major order over the axes kept.
	std::size_t line = 0;
	/// The element.
	double value = 0.0;
};

/**
 * @brief Measure the lines of an array that a reduction along some axes
 * folds, for the bound of a sum.
 *
 * An integer or boolean element counts as the double it converts to,
 * which is how a mean lifts it into its accumulator.
 *
 * @param input The array, on the host.
 * @param axes The axes reduced, each below the rank of @p input, in any
 * order.
 * @return std::vector<reduction_line> One line per element of the output,
 * in row-major order over the axes kept.
 * @throws std::invalid_argument If @p input is not a numerical array, or an
 * axis is out of range.
 */
std::vector<reduction_line> measure_reduction_lines(
	const_array_ref input,
	span<const std::size_t> axes
);

/**
 * @brief Measure the lines that a contraction of two arrays along one axis
 * folds, for the bound of `vecdot`.
 *
 * The terms of a line are the exact products the contraction adds: for
 * real elements x·y, and for complex elements x = a+bi and y = c+di, whose
 * product conj(x)·y the contraction adds, a·c and b·d for the real part and
 * a·d and −b·c for the imaginary part. A line holds the sum of the moduli
 * and the sum of the terms of each part, in double, and whether every term
 * is a whole number that double holds exactly, over the pairs of finite
 * elements; a pair of finite elements whose product overflows double makes
 * the magnitude infinite.
 * An integer element counts as the double it converts to.
 *
 * @param left The first array, on the host.
 * @param right The second array, on the host, of the type of @p left.
 * @param axis The axis contracted, below the larger rank of the two, which
 * are aligned at their last axes; every other axis broadcasts.
 * @return std::vector<reduction_line> One line per element of the output,
 * in row-major order over the broadcast axes but @p axis, each counting
 * the pairs along @p axis.
 * @throws std::invalid_argument If the arrays are not numerical, are of
 * different types, do not broadcast, or @p axis is out of range.
 */
std::vector<reduction_line> measure_vecdot_lines(
	const_array_ref left,
	const_array_ref right,
	std::size_t axis
);

/**
 * @brief Measure the lines that a cross product of two arrays along one
 * axis folds, for the bound of `cross`.
 *
 * Component i of a product is a contraction of two pairs, l[i + 1]·r[i + 2]
 * and −l[i + 2]·r[i + 1], the indices modulo three. Its terms are the exact
 * products: for real elements x·y, and for complex elements x = a+bi and
 * y = c+di, whose product x·y is not conjugated, a·c and −b·d for the real
 * part and a·d and b·c for the imaginary part, each negated with its pair.
 * A line holds them as @ref measure_vecdot_lines holds the terms of a line
 * of two pairs.
 * An integer element counts as the double it converts to.
 *
 * @param left The first array, on the host.
 * @param right The second array, on the host, of the type of @p left.
 * @param axis The axis of the components, below the larger rank of the
 * two, which are aligned at their last axes; every other axis broadcasts.
 * @return std::vector<reduction_line> One line per element of the output,
 * in row-major order over the broadcast axes, @p axis included.
 * @throws std::invalid_argument If the arrays are not numerical, are of
 * different types, do not broadcast, @p axis is out of range, or either
 * array does not hold three components along it.
 */
std::vector<reduction_line> measure_cross_lines(
	const_array_ref left,
	const_array_ref right,
	std::size_t axis
);

/**
 * @brief Which operands of a matrix product are matrices.
 */
enum class matrix_product_form
{
	/// A stack of matrices by a stack of matrices, as `matmul`.
	matrix_matrix,
	/// A stack of matrices by a stack of vectors, as `matvec`.
	matrix_vector,
	/// A stack of conjugated vectors by a stack of matrices, as `vecmat`.
	vector_matrix
};

/**
 * @brief Measure the lines that a matrix product folds, for its bound.
 *
 * A line pairs a row of the left operand with a column of the right one,
 * a vector being one row or one column, and holds its terms as
 * @ref measure_vecdot_lines holds them, the left element conjugated for
 * @ref matrix_product_form::vector_matrix only: for complex elements
 * x = a+bi and y = c+di of `matmul` and `matvec`, a·c and −b·d for the real
 * part and a·d and b·c for the imaginary part.
 *
 * @param left The left array, on the host.
 * @param right The right array, on the host, of the type of @p left.
 * @param form Which operands are matrices: their last two axes, or the last
 * one of a vector, are the core and the axes before them a stack that
 * broadcasts.
 * @return std::vector<reduction_line> One line per element of the output,
 * in row-major order.
 * @throws std::invalid_argument If the arrays are not numerical, are of
 * different types, have fewer axes than their cores or do not broadcast.
 */
std::vector<reduction_line> measure_matrix_product_lines(
	const_array_ref left,
	const_array_ref right,
	matrix_product_form form
);

/**
 * @brief Measure the lines of an array that a reduction along some axes
 * folds, for the bound of a product.
 *
 * @param input The array, on the host.
 * @param axes The axes reduced, each below the rank of @p input, in any
 * order.
 * @return std::vector<product_line> One line per element of the output,
 * in row-major order over the axes kept.
 * @throws std::invalid_argument If @p input is not a numerical array, or an
 * axis is out of range.
 */
std::vector<product_line> measure_product_lines(
	const_array_ref input,
	span<const std::size_t> axes
);

/**
 * @brief Measure the lines of an array that a reduction along some axes
 * folds, for the bound of a logarithm of a sum of exponentials.
 *
 * @param input The array, on the host, of a real floating point type.
 * @param axes The axes reduced, each below the rank of @p input, in any
 * order.
 * @return std::vector<logsumexp_line> One line per element of the output,
 * in row-major order over the axes kept.
 * @throws std::invalid_argument If @p input is not of a real floating
 * point type, or an axis is out of range.
 */
std::vector<logsumexp_line> measure_logsumexp_lines(
	const_array_ref input,
	span<const std::size_t> axes
);

/**
 * @brief List the elements of an array, each with the line a reduction
 * along some axes folds it into.
 *
 * @param input The array, on the host, of a real floating point type.
 * @param axes The axes reduced, each below the rank of @p input, in any
 * order.
 * @return std::vector<line_element> One per element of the array, in
 * row-major order.
 * @throws std::invalid_argument If @p input is not of a real floating
 * point type, or an axis is out of range.
 */
std::vector<line_element> list_line_elements(
	const_array_ref input,
	span<const std::size_t> axes
);

/**
 * @brief Walk the elements of an array in row-major order, each with the
 * line of the elements up to it along an axis, for the bound of a scan.
 *
 * The line of an element holds the elements before it along @p axis and
 * the element itself, measured as @ref measure_reduction_lines measures a
 * line.
 *
 * @param input The array, on the host.
 * @param axis The axis scanned, below the rank of @p input.
 * @param visit Called once per element, in row-major order, with the index
 * of its line in row-major order over the other axes, the line up to it,
 * and its components as @ref measure_reduction_lines reads them: the real
 * part, then the imaginary part, 0 for a real type.
 * @throws std::invalid_argument If @p input is not a numerical array, or
 * @p axis is out of range.
 */
void walk_prefix_lines(
	const_array_ref input,
	std::size_t axis,
	const std::function<void(
		std::size_t,
		const reduction_line&,
		const std::array<double, 2>&
	)> &visit
);

} // namespace cuda
} // namespace rexlib
