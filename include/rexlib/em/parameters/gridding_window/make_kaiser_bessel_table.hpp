// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "kaiser_bessel_table.hpp"

#include <rexlib/core/platform/dynamic_shared_object.h>

#include <cstddef>

namespace rexlib
{
namespace em
{

/**
 * @brief Least number of steps per voxel of distance of the table of a
 * Kaiser-Bessel window, on every backend.
 */
constexpr std::size_t kaiser_bessel_samples_per_voxel = 1024;

/**
 * @brief Derive the table of a Kaiser-Bessel window, which every backend
 * reads the window from.
 *
 * The window I0(beta sqrt(1 - (d / w)^2)) / I0(beta) is sampled at
 * @ref kaiser_bessel_samples_per_voxel points per voxel or a few more, a
 * whole number of steps from 0 to w, with Boost.Math's I0.
 *
 * @param half_width The half-width w, in voxels. Positive.
 * @param shape The shape beta. From 0 to ln of the largest double.
 * @return kaiser_bessel_table The table.
 *
 * @see gridding_profile::kaiser_bessel
 */
REXLIB_API
kaiser_bessel_table make_kaiser_bessel_table(double half_width, double shape);

} // namespace em
} // namespace rexlib
