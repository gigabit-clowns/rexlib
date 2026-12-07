// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "row_insertion_kernel.hpp"
#include "slice_entry.hpp"

#include <backends/cpu/em/skeletons/central_slice/volume_tile.hpp>
#include <backends/cpu/loops/layouts/operand_core.hpp>

#include <complex>
#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Inserts slices into a tile of a volume.
 *
 * A tile is cut into boxes of frequencies of one sign along each axis. A
 * slice is inserted as it is stored and then as its Hermitian half, each
 * time into every box it reaches: row by row, the run of samples of a row
 * that reach the box.
 *
 * @tparam T The real type of the accumulators.
 * @tparam Window The window spreading a sample over the voxels of an axis.
 * @tparam VolumePhase The phase a voxel carries.
 * @tparam SampleWeight The weights of a sample in the accumulators.
 */
template <
	typename T,
	typename Window,
	typename VolumePhase,
	typename SampleWeight
>
class tile_insertion_kernel
{
public:
	using complex_type = std::complex<T>;
	using slice_state_type = typename SampleWeight::template slice_state<T>;
	using row_kernel_type =
		row_insertion_kernel<T, Window, VolumePhase, SampleWeight>;

	/**
	 * @brief Construct a kernel.
	 *
	 * @param row_kernel The kernel inserting the samples of a row.
	 * @param slice_extent The extent n of a slice.
	 * @param slice_core The core of the slices.
	 * @param radial_core The core of the radial weights.
	 */
	tile_insertion_kernel(
		row_kernel_type row_kernel,
		std::size_t slice_extent,
		const operand_core &slice_core,
		const operand_core &radial_core
	);

	/**
	 * @brief Set the tile to insert into.
	 *
	 * @param numerator The numerator, at the voxel (0, 0, 0).
	 * @param denominator The denominator, at the voxel (0, 0, 0).
	 * @param tile The tile.
	 */
	void set_tile(
		complex_type *numerator,
		T *denominator,
		const volume_tile &tile
	) noexcept;

	/**
	 * @brief Insert a slice into the tile.
	 *
	 * A slice without a shell to insert, or whose weight is 0, adds
	 * nothing and is not read.
	 *
	 * @param entry The frame of the slice, its last shell and its weight.
	 * @param state The state of the slice under the sample weights.
	 * @param slice The slice, at its first sample.
	 * @param radial The radial weights of the slice.
	 * @param phases The phase factors of the slice: n / 2 + 1 along x and
	 * then n along y.
	 */
	void insert(
		const slice_entry &entry,
		const slice_state_type &state,
		const complex_type *slice,
		const T *radial,
		const complex_type *phases
	);

private:
	void insert_half(
		bool negated,
		const slice_entry &entry,
		const slice_state_type &state,
		const complex_type *slice,
		const T *radial,
		const complex_type *phases
	);

	row_kernel_type m_row_kernel;
	std::ptrdiff_t m_slice_extent;
	std::ptrdiff_t m_row_stride;
	std::ptrdiff_t m_column_stride;
	std::ptrdiff_t m_radial_stride;
	volume_tile::interval_list_type m_z_intervals;
	volume_tile::interval_list_type m_y_intervals;
	volume_tile::interval_list_type m_x_intervals;
	std::size_t m_z_count;
	std::size_t m_y_count;
	std::size_t m_x_count;
};

} // namespace cpu
} // namespace rexlib

#include "tile_insertion_kernel.inl"
