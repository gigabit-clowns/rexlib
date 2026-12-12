// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_lines.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Get the unit roundoff of the accumulator of a floating point type.
 *
 * @param component_type The type of a component: float16, float32 or
 * float64. Half precision accumulates in single precision.
 * @return double 2^-53 for float64, 2^-24 otherwise.
 */
double get_unit_roundoff(numerical_type component_type) noexcept;

/**
 * @brief Get the distance two roundings of values within a reach of one
 * another add when both go to half precision.
 *
 * @param reach The largest modulus either value may have.
 * @return double An epsilon of half precision of twice the reach, or
 * half the smallest subnormal each.
 */
double measure_half_rounding(double reach);

/**
 * @brief Get |S| of one part of a line, inflated by its own rounding in
 * double.
 *
 * @param line The line.
 * @param part The part: 0 for the real one, 1 for the imaginary one.
 * @return double The modulus of the sum of the terms of that part.
 */
double measure_sum_modulus(const reduction_line &line, std::size_t part);

/**
 * @brief Get the greatest distance of a fold of one part of a line from
 * the exact sum of its terms, on one side.
 *
 * Each term reaches the result through at most @p roundings roundings,
 * each relative to the value it rounds, so the fold is within γ(k)·M of
 * the exact sum, M being the magnitude of the part (Higham, Lemma 3.1).
 * A rounding into the subnormal range errs by up to half the smallest
 * subnormal instead, which @p underflows of them, each carried through the
 * later roundings, add to.
 *
 * @param component_type The type of a component of the accumulator.
 * @param line The line.
 * @param part The part: 0 for the real one, 1 for the imaginary one.
 * @param roundings k, the most roundings any term passes through.
 * @param underflows How many roundings may land in the subnormal range
 * other than in an addition, which is exact there.
 * @return double 0 where every term is a whole number and the magnitude
 * small enough that no rounding happens, infinite where the order decides
 * whether the fold overflows or γ(k) is not defined, and otherwise
 * γ(k)·M plus the underflows, with the magnitude inflated by its own
 * rounding in double.
 */
double measure_fold_error(
	numerical_type component_type,
	const reduction_line &line,
	std::size_t part,
	std::uint64_t roundings,
	std::uint64_t underflows
) noexcept;

/**
 * @brief Get the greatest distance of two folds of one part of a line,
 * each within @ref measure_fold_error of the exact sum, once both are
 * stored in their element type.
 *
 * @param component_type The type of a component of the output.
 * @param line The line.
 * @param part The part: 0 for the real one, 1 for the imaginary one.
 * @param roundings k, as @ref measure_fold_error takes it.
 * @param underflows As @ref measure_fold_error takes it.
 * @return double Twice the error of a fold, plus the two roundings to half
 * precision where the output is half precision; 0 where no fold rounds,
 * and infinite where the order decides an overflow, of the accumulator or
 * of the half precision output.
 */
double measure_fold_distance(
	numerical_type component_type,
	const reduction_line &line,
	std::size_t part,
	std::uint64_t roundings,
	std::uint64_t underflows
) noexcept;

} // namespace cuda
} // namespace rexlib
