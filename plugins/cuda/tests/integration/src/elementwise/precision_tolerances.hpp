// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/tolerance.hpp"
#include "elementwise_subject.hpp"

#include <cstddef>

namespace rexlib
{
namespace cuda
{

/**
 * @brief How closely the results of a floating point computation agree in
 * each of the three precisions.
 *
 * Exact in all three unless said otherwise.
 */
struct precision_tolerances
{
	/// The tolerance of half precision results.
	tolerance in_half;
	/// The tolerance of single precision results.
	tolerance in_single;
	/// The tolerance of double precision results.
	tolerance in_double;
};

/**
 * @brief Make the tolerances of an operation whose outputs are exact but
 * for floating point and complex inputs.
 *
 * @param output_count The number of outputs, which share a tolerance.
 * @param real The tolerances for floating point inputs, by their precision.
 * @param complex The tolerances for complex inputs, by their precision.
 * @return elementwise_subject::tolerances_maker Gives the tolerance of the
 * precision of a floating point or a complex type, and an exact one for
 * any other type, for each output.
 */
elementwise_subject::tolerances_maker make_tolerances_by_precision(
	std::size_t output_count,
	const precision_tolerances &real,
	const precision_tolerances &complex = precision_tolerances()
);

} // namespace cuda
} // namespace rexlib
