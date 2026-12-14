// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "kaiser_bessel_table.hpp"

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Derive the table of a Kaiser-Bessel window.
 *
 * The window I0(beta sqrt(1 - (d / w)^2)) / I0(beta) is sampled at about
 * @p samples_per_voxel points per voxel, a whole number of steps from 0 to
 * w, with Boost.Math's I0.
 *
 * @param half_width The half-width w, in voxels. Positive.
 * @param shape The shape beta. From 0 to ln of the largest double.
 * @param samples_per_voxel The least number of steps per voxel.
 * @return kaiser_bessel_table The table.
 */
kaiser_bessel_table make_kaiser_bessel_table(
	double half_width,
	double shape,
	std::size_t samples_per_voxel
);

} // namespace cpu
} // namespace rexlib
