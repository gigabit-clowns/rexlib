// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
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

} // namespace cuda
} // namespace rexlib
