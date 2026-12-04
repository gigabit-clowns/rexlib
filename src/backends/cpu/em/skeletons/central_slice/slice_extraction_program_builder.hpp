// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/slice_extraction_kernel_factory.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp> // editorconfig-checker-disable-line

namespace rexlib
{
namespace cpu
{

/**
 * @brief Program builder for the operations that extract slices from the
 * spectrum of a volume.
 *
 * @tparam Op The operation. Its inputs are the volume, the transform and
 * the radial weights, its output is the slice, and it provides
 * `get_window()`.
 */
template <typename Op>
using slice_extraction_program_builder =
	batched_core_program_builder<Op, slice_extraction_kernel_factory>;

} // namespace cpu
} // namespace rexlib
