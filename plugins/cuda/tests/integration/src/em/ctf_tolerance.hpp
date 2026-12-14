// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/tolerance.hpp"

#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Measure the distance each element of a CTF may lie from its value
 * on the other backend.
 *
 * Both backends evaluate sin(φ(k)) in the element type T, with
 * φ = d·s − a·s² + p + x·(k_x² − k_y²) + y·k_x·k_y and s = k_x² + k_y², from
 * coefficients d, a, p, x and y derived from the parameters in double
 * precision (x and y in two dimensions only). The frequencies, their
 * squares, their products, s and k_x² − k_y² are whole numbers below 2^24,
 * which T holds. Each side therefore rounds a term at most `c` times, the
 * product s·s, the product by its coefficient and each of the sums after
 * it, whether or not nvcc or the host compiler fuses them: c = 4 in one
 * dimension and 6 in two. Each side lies within γ(c) of the sum of the
 * moduli of the terms, and the two within 2·γ(c), with γ(c) =
 * c·u / (1 − c·u) and u the unit roundoff of T.
 *
 * In two dimensions x and y are cast to T from the double cosine and sine
 * of the angle, which the device and the host may round apart, so either
 * may differ by one unit in the last place of T: ε_T·(|x·(k_x² − k_y²)| +
 * |y·k_x·k_y|) more.
 *
 * The sine passes the error of its argument on, at most unchanged, and adds
 * its own: two units in the last place on the device, as the CUDA
 * programming guide documents for sinf and sin, and one on the host, each
 * at most ε_T for a value of modulus at most 1. The distance is therefore
 * that of the phase plus 3·ε_T.
 *
 * The distance is infinite where a term or its sum is not finite or may
 * overflow T, since the order the terms are summed in then decides whether
 * the phase is finite.
 *
 * @param type The element type, float32 or float64.
 * @param parameters The parameters on the host, with the parameters of an
 * element along the last axis: the defocus and the phase shift in one
 * dimension; the two defoci, the angle and the phase shift in two.
 * @param rank The rank of the core of the output: 1 or 2.
 * @param extent The number of samples n along each axis of an image.
 * @param optics The optics.
 * @param pixel_size The size of a pixel, in angstroms.
 * @return std::vector<double> The distance of each element of the output,
 * in row-major order: the batch elements of @p parameters, then the
 * frequencies k ≤ n / 2, along rows of n frequencies in two dimensions,
 * the negative ones last.
 * @throws std::invalid_argument If the type is not float32 or float64, the
 * rank is not 1 or 2, or the last axis does not hold the parameters of
 * the rank.
 */
std::vector<double> measure_ctf_distances(
	numerical_type type,
	const_array_ref parameters,
	std::size_t rank,
	std::size_t extent,
	const em::ctf_optics &optics,
	double pixel_size
);

/**
 * @brief Make the tolerance of a CTF.
 *
 * @param type The element type.
 * @param rank The rank of the core of the output: 1 or 2.
 * @param extent The number of samples along each axis of an image.
 * @param optics The optics.
 * @param pixel_size The size of a pixel, in angstroms.
 * @return tolerance The distance of each element, as
 * @ref measure_ctf_distances gives it from the parameters.
 */
tolerance make_ctf_tolerance(
	numerical_type type,
	std::size_t rank,
	std::size_t extent,
	const em::ctf_optics &optics,
	double pixel_size
);

} // namespace cuda
} // namespace rexlib
