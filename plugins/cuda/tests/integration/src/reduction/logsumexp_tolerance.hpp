// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_lines.hpp"

#include "../differential/tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief What the compute type and the storage type of a real floating
 * point element type round by, for the bounds of a sum of exponentials.
 */
struct logsumexp_rounding
{
	/// The unit roundoff of the compute type.
	double compute_roundoff;
	/// The ULPs of the exponential in the compute type, on either side.
	double exponential_ulps;
	/// The least distance between two subnormal values of the compute
	/// type, half of which a rounding among them moves a value by at most.
	double compute_absolute;
	/// What rounding the compute type to the storage type moves a value by,
	/// relative to it.
	double storage_roundoff;
	/// What the same rounding moves a value by at most among subnormal
	/// values, where it is absolute.
	double storage_absolute;
	/// The least value that rounds to infinity in the storage type.
	double overflow;
};

/**
 * @brief Get what an element type rounds by.
 *
 * @param type The element type, real floating point.
 * @return logsumexp_rounding Its rounding: float for float16 and float32,
 * double for float64, with `expf` within 2 ULPs on either side and `exp`
 * within 1.
 */
logsumexp_rounding get_logsumexp_rounding(numerical_type type) noexcept;

/**
 * @brief Get the greatest relative error of the sum of the exponentials of
 * a line on one side.
 *
 * `L = Σ exp(x − M)` over the finite elements, folded as
 * @ref measure_logsumexp_distance describes: `g + 2·(u_c + u_d)·S·(1 + g)
 * / L`.
 *
 * @param type The element type, real floating point.
 * @param line The line, with a finite element.
 * @return double The relative error.
 */
double measure_logsumexp_sum_error(
	numerical_type type,
	const logsumexp_line &line
);

/**
 * @brief Get the greatest distance two logarithms of sums of exponentials
 * of the same line may be apart.
 *
 * Both sides keep the largest element met, in the compute type `c` of the
 * element type (float for float16 and float32, double for float64), and
 * the sum of the exponentials of the others relative to it, in double; the
 * result is `M + log1p(L − 1)`, computed in the compute type, with `M` the
 * largest element and `L = Σ exp(x − M)` over the finite elements. Each term of
 * `L` reaches the sum with a relative error of at most:
 *
 * - `u_c·(M − x)` from the difference `x − m` it takes its exponential
 *   of, `m` being the largest element when it came, no larger than `M`;
 * - `2·k_c·u_c` from that exponential, of `k_c` ULPs: 1 in Highway and 2
 *   in NVIDIA's `expf`, 1 in both in double;
 * - `2·k_d·u_d + u_d` for each time it is rescaled to a larger element,
 *   by an exponential in double, and for each addition, at most `n − 1`
 *   of each in any order; the differences rescaled by add up to at most
 *   `M − x`, which the double's `u_d·(M − x)` covers.
 *
 * So `|ΔL| ≤ g·L + 2·(u_c + u_d)·S·(1 + g)`, with
 * `g = (1 + 2·k_c·u_c)·(1 + (2·k_d + 1)·u_d)^(n−1) − 1` and `S` the spread
 * of the line. A relative error `δ` of `L` moves its logarithm by at most
 * `δ / (1 − δ)`. The sum, converted to the compute type unless that is
 * double, moves its `log1p` by at most `u_c`; `log1p` adds 1 ULP of itself
 * on both sides, in glibc and NVIDIA's alike, and the sum with `M` a
 * rounding in the compute type. The two results are within twice that,
 * plus the rounding of each to the storage type, relative to the result or
 * absolute among subnormal values. Near zero, where `M` and the logarithm
 * cancel, this leaves a result in float many ULPs of itself apart.
 *
 * - A line with a NaN, or with +inf, is a NaN or +inf on both sides, and a
 *   line of no finite element is -inf: exact.
 * - A line of one finite element, beside any -inf, is that element on both
 *   sides: exact.
 * - A result that may round to an infinity in the storage type on one side
 *   and not on the other is unbounded.
 *
 * @param type The element type, real floating point.
 * @param line The line.
 * @return double The distance.
 */
double measure_logsumexp_distance(
	numerical_type type,
	const logsumexp_line &line
);

/**
 * @brief Make the tolerance of a logarithm of a sum of exponentials along
 * some axes.
 *
 * @param type The element type of the input and of the output.
 * @param axes The axes reduced.
 * @return tolerance The distance of each element, as
 * @ref measure_logsumexp_distance gives it from the line of the input it
 * folds.
 */
tolerance make_logsumexp_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes
);

} // namespace cuda
} // namespace rexlib
