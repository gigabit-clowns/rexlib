// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/parameters/gridding_window/gridding_window_evaluator.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volume.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_frame.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <core/layout/operand_core.hpp>

#include <rexlib/em/ops/parameters/gridding_window.hpp>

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
 * extracts the rows of the slice from the prepared form of the volume,
 * which the threads it is handed share out. A row is written by one thread
 * and reads the volume alone, so the result does not depend on the split.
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
	 * @param volume The prepared form of the volume, with @ref get_guard
	 * guard planes or more.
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
		const prepared_slice_volume<T> &volume,
		const T *transform,
		const T *radial_weights,
		std::ptrdiff_t radial_stride,
		const slice_disc &disc
	) const;

	/**
	 * @brief Get the number of guard planes the prepared form of a volume
	 * needs.
	 *
	 * With them, every sample of a slice through a transform whose rotation
	 * is orthonormal reads its voxels where they lie: a sample reaches
	 * (n / 2 + 1 / 2) N / n, and its window half the taps beyond. Fewer
	 * give the same result, slower.
	 *
	 * @return std::size_t The tap count of the window plus N / (2 n)
	 * rounded up.
	 */
	std::size_t get_guard() const noexcept;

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
	template <typename Window>
	void extract_rows(
		const Window &window,
		const loop_schedule &inner,
		complex_type *slice,
		const prepared_slice_volume<T> &volume,
		const slice_frame &frame,
		const complex_type *phases,
		const T *radial_weights,
		std::ptrdiff_t radial_stride,
		const slice_disc &disc
	) const;

	sincos_run_function<double> m_sincos;
	gridding_window_evaluator<T> m_window;
	operand_core m_slice_core;
	operand_core m_volume_core;
	operand_core m_transform_core;
	std::size_t m_row_cost;
};

} // namespace cpu
} // namespace rexlib

#include "slice_extractor.inl"
