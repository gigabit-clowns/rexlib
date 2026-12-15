// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/tolerance.hpp"

#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Work out how far each element of an extraction of slices may lie
 * from the CPU's.
 *
 * An element is a sum of taps^3 terms kappa(g - K) V(g), times a phase and
 * the radial weight r, with K the same bits on both sides. Its distance is
 * (taps^3 + 8) eps |r| sum |kappa(g - K)| |V(g)|, eps the machine epsilon
 * of the type: the rounding of the sum, of the weights (a device evaluates
 * a Kaiser-Bessel weight within two roundings of the CPU) and of the
 * phases. It is 0 where both write 0: outside the slice's disc and where r
 * is 0.
 *
 * In complex128 it adds what the CPU's phases lose by rounding their angle
 * before reducing it: for the slice's phase, 2 pi (|k_x s_x| + |k_y s_y|) /
 * n times eps |r| |sum kappa V|, s = c + t; for an odd N, the volume's
 * phase, 2 pi |g_x + g_y + g_z| C / N times eps for each term.
 *
 * With coarse weights and the linear window it adds, in complex64, what
 * the contract lets them differ by, 2^-6 |r| sum |V(g)|. complex128 has no
 * linear texture on the device, which weighs it exactly.
 *
 * @param volume The volumes.
 * @param transform The transforms.
 * @param radial The radial weights.
 * @param extent The extent n of the slices.
 * @param window The window.
 * @param precision The precision of the weights.
 * @return std::vector<double> One distance per element of the slices, in
 * row-major order.
 */
std::vector<double> measure_slice_extraction_distances(
	const_array_ref volume,
	const_array_ref transform,
	const_array_ref radial,
	std::size_t extent,
	const em::gridding_window &window,
	em::weight_precision precision = em::weight_precision::exact
);

/**
 * @brief Make the tolerance of an extraction of slices.
 *
 * @param extent The extent n of the slices.
 * @param window The window.
 * @param precision The precision of the weights.
 * @return tolerance The distances of @ref measure_slice_extraction_distances,
 * a zero agreeing with a zero of either sign.
 */
tolerance make_slice_extraction_tolerance(
	std::size_t extent,
	const em::gridding_window &window,
	em::weight_precision precision = em::weight_precision::exact
);

} // namespace cuda
} // namespace rexlib
