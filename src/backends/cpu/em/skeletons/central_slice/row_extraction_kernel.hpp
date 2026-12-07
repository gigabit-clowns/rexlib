// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "extraction_row.hpp"

#include <backends/cpu/em/skeletons/central_slice/tap_range.hpp>
#include <backends/cpu/loops/layouts/operand_core.hpp>

#include <rexlib/core/platform/constexpr.hpp>

#include <array>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Extracts the samples of a row of a slice from a volume.
 *
 * A sample reads the voxels of the full spectrum of the volume its window
 * reaches. The volume stores the voxels whose frequency along x is 0 or
 * above. A voxel g below that is read as the conjugate of the voxel at -g.
 * A voxel beyond half the extent along any axis adds nothing. With an even
 * extent, the frequencies at half the extent and at minus that are the
 * same stored element along every axis.
 *
 * A run of samples is processed in chunks. For a chunk, the kernel first
 * computes where each sample lands and the weights of the voxels it
 * reaches, as row_insertion_kernel does. Then it gathers each sample.
 *
 * @tparam T The real type of the volume.
 * @tparam Window The window weighing the voxels of an axis around a sample.
 * @tparam VolumePhase The phase a voxel carries when a slice is inserted.
 * A voxel is read with its conjugate.
 */
template <typename T, typename Window, typename VolumePhase>
class row_extraction_kernel
{
public:
	using complex_type = std::complex<T>;
	using factor_type = typename VolumePhase::factor_type;

	/**
	 * @brief Number of samples a pass covers.
	 *
	 * The value is a guess. It is not tuned to any machine.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t chunk_size = 64;

	/**
	 * @brief Construct a kernel.
	 *
	 * @param window The window.
	 * @param phase The phase of the voxels.
	 * @param volume_extent The extent N of the volume.
	 * @param volume_core The core of the volume.
	 * @param volume The volume, at the voxel (0, 0, 0).
	 */
	row_extraction_kernel(
		const Window &window,
		const VolumePhase &phase,
		std::size_t volume_extent,
		const operand_core &volume_core,
		const complex_type *volume
	);

	/**
	 * @brief Extract a run of samples of a row.
	 *
	 * @param row The row.
	 * @param begin The first sample. Not negative.
	 * @param end One past the last sample.
	 */
	void extract(
		const extraction_row<T> &row,
		std::ptrdiff_t begin,
		std::ptrdiff_t end
	);

private:
	using coordinate_array_type = std::array<T, chunk_size>;
	using index_array_type = std::array<std::int32_t, chunk_size>;

	complex_type gather(
		std::ptrdiff_t sample,
		std::ptrdiff_t first_x,
		std::ptrdiff_t first_y,
		std::ptrdiff_t first_z
	) const noexcept;

	void add_row(
		std::ptrdiff_t y,
		std::ptrdiff_t z,
		std::ptrdiff_t first_x,
		std::ptrdiff_t direction,
		const tap_range &taps,
		std::ptrdiff_t sample,
		T window,
		T &real,
		T &imaginary
	) const noexcept;

	std::ptrdiff_t get_stored(std::ptrdiff_t frequency) const noexcept;

	static void add_conjugated(
		T factor,
		T value_real,
		T value_imaginary,
		T &real,
		T &imaginary
	) noexcept;

	static void add_conjugated(
		const complex_type &factor,
		T value_real,
		T value_imaginary,
		T &real,
		T &imaginary
	) noexcept;

	const Window *m_window;
	const VolumePhase *m_phase;
	std::ptrdiff_t m_extent;
	std::ptrdiff_t m_half_extent;
	std::ptrdiff_t m_lowest_mirrored;
	std::array<std::ptrdiff_t, 3> m_volume_strides;
	const complex_type *m_volume;
	std::array<std::vector<T>, 3> m_window_weights;
};

} // namespace cpu
} // namespace rexlib

#include "row_extraction_kernel.inl"
