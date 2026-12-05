// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/parameters/gridding_window/gridding_window_evaluator.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/alternating_sign.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_frame.hpp>
#include <backends/cpu/em/skeletons/central_slice/tabulated_phase.hpp>
#include <backends/cpu/loops/layouts/operand_core.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <boost/variant2/variant.hpp>

#include <complex>
#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Extracts slices from the half spectra of volumes.
 *
 * An extraction settles the slice: its frame and its phase tables. Then it
 * extracts the rows of the slice, which the threads it is handed share
 * out. A row is written by one thread and reads the volume alone, so the
 * result does not depend on the split.
 *
 * The elements of the slice outside the disc it is given are written as 0.
 *
 * @tparam T The real type of the operands.
 *
 * @see em::extract_slices_operation
 */
template <typename T>
class slice_extractor
{
public:
	using complex_type = std::complex<T>;

	/**
	 * @brief Construct an extractor.
	 *
	 * @param window The gridding window.
	 * @param slice_core The core of the slices, of extents
	 * (n, n / 2 + 1).
	 * @param volume_core The core of the volumes, of extents
	 * (N, N, N / 2 + 1).
	 * @param transform_core The core of the transforms, of extents (3, 4).
	 */
	slice_extractor(
		const em::gridding_window &window,
		const operand_core &slice_core,
		const operand_core &volume_core,
		const operand_core &transform_core
	);

	/**
	 * @brief Extract a slice.
	 *
	 * @param inner The threads to spread the rows over.
	 * @param slice Receives the slice.
	 * @param volume The volume.
	 * @param transform The transform.
	 * @param radial_weights The radial weight of the shell 0.
	 * @param radial_stride The distance between the weights of two shells,
	 * in elements.
	 * @param disc The samples to extract, of a slice of the extent of the
	 * slices.
	 */
	void extract(
		const loop_schedule &inner,
		complex_type *slice,
		const complex_type *volume,
		const T *transform,
		const T *radial_weights,
		std::ptrdiff_t radial_stride,
		const slice_disc &disc
	) const;

	/**
	 * @brief Get the cost of extracting one slice.
	 *
	 * @return std::size_t The number of voxels the samples of a slice read.
	 */
	std::size_t get_slice_cost() const noexcept;

	/**
	 * @brief Get the number of rows of a slice.
	 *
	 * @return std::size_t The extent n.
	 */
	std::size_t get_row_count() const noexcept;

private:
	using phase_type = boost::variant2::variant<
		alternating_sign<T>,
		tabulated_phase<T>
	>;

	static phase_type make_phase(std::size_t volume_extent);

	template <typename Window, typename VolumePhase>
	void extract_rows(
		const Window &window,
		const VolumePhase &phase,
		const loop_schedule &inner,
		complex_type *slice,
		const complex_type *volume,
		const slice_frame &frame,
		const complex_type *phases,
		const T *radial_weights,
		std::ptrdiff_t radial_stride,
		const slice_disc &disc
	) const;

	gridding_window_evaluator<T> m_window;
	phase_type m_phase;
	operand_core m_slice_core;
	operand_core m_volume_core;
	operand_core m_transform_core;
	std::size_t m_row_cost;
};

} // namespace cpu
} // namespace rexlib

#include "slice_extractor.inl"
