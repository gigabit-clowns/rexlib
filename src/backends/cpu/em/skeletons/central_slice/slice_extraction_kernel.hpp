// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/slice_extractor.hpp>
#include <backends/cpu/loops/layouts/operand_core.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>

#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <complex>
#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Batch element kernel extracting a slice from a volume.
 *
 * A call extracts the slice up to the last shell with a weight. The
 * threads it is handed share out the rows of the slice, and the result
 * does not depend on the split.
 *
 * The elements of a frequency that is not extracted are written as 0.
 *
 * @tparam T The real type of the operands.
 *
 * @see em::extract_slices_operation
 * @see slice_extractor
 */
template <typename T>
class slice_extraction_kernel
{
public:
	using complex_type = std::complex<T>;

	/**
	 * @brief Construct the kernel of a program.
	 *
	 * @param window The gridding window.
	 * @param slice_core The core of the slices, of extents
	 * (n, n / 2 + 1).
	 * @param volume_core The core of the volumes, of extents
	 * (N, N, N / 2 + 1).
	 * @param transform_core The core of the transforms, of extents (3, 4).
	 * @param radial_stride The stride of the radial weights, in elements.
	 */
	slice_extraction_kernel(
		const em::gridding_window &window,
		const operand_core &slice_core,
		const operand_core &volume_core,
		const operand_core &transform_core,
		std::ptrdiff_t radial_stride
	);

	/**
	 * @brief Extract the slice of a batch element.
	 *
	 * @param plan The plan of the program. Not read.
	 * @param inner The threads to spread the rows over.
	 * @param slice Receives the slice.
	 * @param volume The volume.
	 * @param transform The transform.
	 * @param radial_weights The radial weights.
	 */
	void operator()(
		const batched_core_layout_plan &plan,
		const loop_schedule &inner,
		complex_type *slice,
		const complex_type *volume,
		const T *transform,
		const T *radial_weights
	) const;

	/**
	 * @brief Get the cost of extracting one slice.
	 *
	 * @return std::size_t The number of voxels the samples of a slice read.
	 */
	std::size_t get_element_cost() const noexcept;

	/**
	 * @brief Get the iterations of an extraction that may be spread.
	 *
	 * @return std::size_t The number of rows of a slice.
	 */
	std::size_t get_inner_count() const noexcept;

private:
	slice_extractor<T> m_extractor;
	std::size_t m_extent;
	std::size_t m_shell_count;
	std::ptrdiff_t m_radial_stride;
};

} // namespace cpu
} // namespace rexlib

#include "slice_extraction_kernel.inl"
