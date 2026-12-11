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

	/// Whether some component is a NaN or an infinity.
	std::array<bool, 2> have_non_finite = {};
};

/**
 * @brief Measure the lines of a floating point or complex array that a
 * reduction along some axes folds.
 *
 * @param input The array, on the host.
 * @param axes The axes reduced, each below the rank of @p input, in any
 * order.
 * @return std::vector<reduction_line> One line per element of the output,
 * in row-major order over the axes kept.
 * @throws std::invalid_argument If @p input is neither a floating point nor
 * a complex array, or an axis is out of range.
 */
std::vector<reduction_line> measure_reduction_lines(
	const_array_ref input,
	span<const std::size_t> axes
);

} // namespace cuda
} // namespace rexlib
