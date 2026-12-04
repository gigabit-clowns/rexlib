// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/slice_extraction_kernel.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>

#include <rexlib/core/meta/type_list.hpp>

#include <complex>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Kernel factory of batched_core_program_builder for the
 * extractions of slices from a volume.
 */
struct slice_extraction_kernel_factory
{
	/**
	 * @brief Make the batch element kernel of a program.
	 *
	 * @tparam Op The operation. Its inputs are the volume, the transform
	 * and the radial weights, its output is the slice, and it provides
	 * `get_window()`.
	 * @tparam T The real type of the operands.
	 * @param operation The operation.
	 * @param output_types Element types of the outputs.
	 * @param input_types Element types of the inputs.
	 * @param plan The plan of the program.
	 * @return slice_extraction_kernel<T> The kernel.
	 */
	template <typename Op, typename T>
	slice_extraction_kernel<T> operator()(
		const Op &operation,
		type_list<std::complex<T>> output_types,
		type_list<std::complex<T>, T, T> input_types,
		const batched_core_layout_plan &plan
	) const;
};

} // namespace cpu
} // namespace rexlib

#include "slice_extraction_kernel_factory.inl"
