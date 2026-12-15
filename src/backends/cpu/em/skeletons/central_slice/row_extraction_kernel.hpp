// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "extraction_row.hpp"

#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volume.hpp>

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
 * @brief Extracts the samples of a row of a slice from the prepared form
 * of a volume.
 *
 * A sample reads the voxels of the full spectrum its window reaches, each
 * with the phase of the volume, as prepared_slice_volume holds them. A
 * sample with a voxel at g_x >= 0 reads them all where they lie. One whose
 * voxels all lie below 0 reads -g and conjugates, except that the voxel
 * g_x = -N / 2 of an even N is the stored plane N / 2 at its own (g_y,
 * g_z), not conjugated. A sample whose window leaves the form reads each
 * voxel in turn, the ones beyond it as 0.
 *
 * A run of samples is processed in chunks. For a chunk, the kernel first
 * computes where each sample lands and the weights of the voxels it
 * reaches, as row_insertion_kernel does. Then it gathers each sample.
 *
 * @tparam T The real type of the volume.
 * @tparam Window The window weighing the voxels of an axis around a sample.
 */
template <typename T, typename Window>
class row_extraction_kernel
{
public:
	using complex_type = std::complex<T>;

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
	 * @param volume The prepared form of the volume.
	 */
	row_extraction_kernel(
		const Window &window,
		const prepared_slice_volume<T> &volume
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
	using voxel_type = std::array<std::ptrdiff_t, 3>;

	bool covers(
		const std::array<index_array_type, 3> &first_voxels,
		std::int32_t count
	) const noexcept;

	complex_type gather(
		std::ptrdiff_t sample,
		const voxel_type &first
	) const noexcept;

	complex_type gather_covered(
		std::ptrdiff_t sample,
		const voxel_type &first
	) const noexcept;

	complex_type gather_in_place(
		std::ptrdiff_t sample,
		const voxel_type &first,
		std::ptrdiff_t direction,
		std::ptrdiff_t folded_tap
	) const noexcept;

	complex_type gather_each(
		std::ptrdiff_t sample,
		const voxel_type &first
	) const noexcept;

	complex_type read(const voxel_type &voxel) const noexcept;

	const Window *m_window;
	const prepared_slice_volume<T> *m_volume;
	std::ptrdiff_t m_taps;
	std::ptrdiff_t m_half_extent;
	std::ptrdiff_t m_reach;
	bool m_is_guarded;
	bool m_is_even;
	std::array<std::vector<T>, 3> m_window_weights;
};

} // namespace cpu
} // namespace rexlib

#include "row_extraction_kernel.inl"
