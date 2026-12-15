// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/dynamic_shared_object.h>

#include <ostream>

namespace rexlib
{
namespace em
{

/**
 * @brief How exactly an operation weighs the voxels around a sample with a
 * gridding window.
 *
 * @see extract_slices_operation
 */
enum class weight_precision
{
	/**
	 * @brief Each weight is kappa(g - K), as the window defines it.
	 */
	exact,

	/**
	 * @brief The weights of the linear window may differ from kappa(g - K)
	 * by up to 2^-6 each, where a backend has a faster way to apply them.
	 *
	 * Every other window is weighed exactly. Which weights are used is the
	 * backend's and the device's.
	 */
	coarse
};

REXLIB_API
const char* to_string(weight_precision precision) noexcept;

REXLIB_API
std::ostream& operator<<(std::ostream &os, weight_precision precision);

} // namespace em
} // namespace rexlib
