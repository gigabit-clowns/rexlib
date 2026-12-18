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
 * (taps^3 + 8 + 5 f) eps |r| sum |kappa(g - K)| |V(g)|, eps the machine
 * epsilon of the type: the rounding of the sum, of the weights (a device
 * evaluates a Kaiser-Bessel weight within two roundings of the CPU) and of
 * the products, and 5 eps for each of the f factors of the slice's
 * translation evaluated in the type, 1 in complex64 (the device's) and 3
 * in complex128 (the device's and the CPU's two). It is 0 where both write
 * 0: outside the slice's disc and where r is 0.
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
 * @brief What bounds the elements of some slices: how far each may lie
 * from the CPU's, and its modulus.
 */
struct slice_bounds
{
	/// The distance of each element, as
	/// @ref measure_slice_extraction_distances works it out.
	std::vector<double> distances;
	/// A bound of the modulus of each element as its terms are exact,
	/// sum |kappa(g - K)| |V(g)|; either side's lies within its distance
	/// of it.
	std::vector<double> moduli;
};

/**
 * @brief Work out the bounds of the slices a matching extracts: those of
 * an extraction with a weight of 1 on every shell.
 *
 * @param volume The volumes.
 * @param transform The transforms.
 * @param extent The extent n of the slices.
 * @param window The window.
 * @param precision The precision of the weights.
 * @return slice_bounds The bounds of each element of the slices of the
 * broadcast batch of the volumes and the transforms, in row-major order.
 */
slice_bounds measure_unweighted_slice_bounds(
	const_array_ref volume,
	const_array_ref transform,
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
