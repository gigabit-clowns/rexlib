// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "slice_insertion_geometry.hpp"

#include <rexlib/backends/portable/annotations.hpp>

#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief One prepared slice, as the first stage of an insertion leaves it.
 *
 * The stored half of the slice has n rows of h = n / 2 + 1 elements, the
 * row of frequency k_y at k_y, wrapped into [0, n).
 *
 * @tparam T The real type of the slice.
 */
template <typename T>
struct prepared_slice_view
{
	/// The numerator's samples, real and imaginary parts interleaved.
	const T *values;
	/// The denominator's samples.
	const T *weights;
	/// Per row, the base (T)(k_y y_step) of its samples along each axis.
	const T *row_bases;
	/// Per shell, h of them, whether the slice inserts its samples.
	const std::uint8_t *shells;
	/// The extent n of the slice.
	std::int32_t extent;
};

/**
 * @brief Places a sample as the CPU places it: the product of the step
 * and the frequency, then the sum with the row's base, each rounded and
 * never contracted.
 *
 * On a host this relies on the compiler not contracting the expression,
 * as the CPU's insertion does; x86-64 without FMA does not.
 */
struct unfused_placement
{
	/**
	 * @brief Place a sample along an axis.
	 */
	REXLIB_PORTABLE_FUNCTION
	float operator()(float base, float k, float step) const noexcept;

	/**
	 * @brief Place a sample along an axis.
	 */
	REXLIB_PORTABLE_FUNCTION
	double operator()(double base, double k, double step) const noexcept;
};

/**
 * @brief Add the terms that one slice adds to a voxel of the full
 * spectrum.
 *
 * For every sample k of the full spectrum of the slice whose window places
 * a tap on g, adds κ(g - K(k)) (v(k), d(k)), with v conjugated for
 * k_x < 0, which the slice holds as the conjugate of -k. A sample is a
 * term when the slice holds its frequency and inserts its shell. The
 * window's own get_first_voxel decides the taps, so the terms are those
 * the CPU's scatter adds to g, weights of 0 included. The geometry bounds
 * the candidates and admits more than those: a voxel that
 * slice_meets_voxel rejects has none.
 *
 * The terms are added in the order of k_y, then of k_x, onto what the
 * three sums hold.
 *
 * @param geometry The geometry of the slice. Active.
 * @param slice The slice.
 * @param window The window, as portable code places with it.
 * @param placement How a sample is placed along an axis.
 * @param g_x The frequency of the voxel along x.
 * @param g_y The frequency of the voxel along y.
 * @param g_z The frequency of the voxel along z.
 * @param real The real part of the numerator.
 * @param imaginary The imaginary part of the numerator.
 * @param denominator The denominator.
 */
template <typename T, typename Window, typename Placement>
REXLIB_PORTABLE_FUNCTION
void gather_slice_voxel(
	const slice_insertion_geometry<T> &geometry,
	const prepared_slice_view<T> &slice,
	const Window &window,
	const Placement &placement,
	std::int32_t g_x,
	std::int32_t g_y,
	std::int32_t g_z,
	T &real,
	T &imaginary,
	T &denominator
) noexcept;

} // namespace cuda
} // namespace rexlib

#include "slice_voxel_gather.inl"
