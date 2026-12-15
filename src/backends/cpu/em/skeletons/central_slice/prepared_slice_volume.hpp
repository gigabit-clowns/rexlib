// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/loop_schedule.hpp>

#include <array>
#include <complex>
#include <cstddef>
#include <memory>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The spectrum of a volume laid out for the extraction of slices.
 *
 * For a volume of extent N, with h = N / 2 and G guard planes, the form
 * holds the voxels g of the full spectrum with g_x in [-G, h + G] and g_y,
 * g_z in [-h - G, h + G], x fastest, then y, then z. The voxel g holds
 * W(g) = V(g) exp(2 pi i g . C / N), C = (h, h, h): V(g) read by
 * portable::find_stored_voxel, or 0 beyond h. The factor is (-1)^(g_x +
 * g_y + g_z) for an even N, and exp(2 pi i m / N), m = (g_x + g_y + g_z) h
 * mod N, for an odd one.
 *
 * So a voxel is read where it lies, without a fold into the stored half,
 * a mirror, a phase or a clip, as long as its window lies in the form: the
 * planes below x = 0 serve the samples near it, and the guard planes beyond
 * h read 0.
 *
 * @tparam T The real type of the volume.
 */
template <typename T>
class prepared_slice_volume
{
public:
	using complex_type = std::complex<T>;

	/**
	 * @brief Allocate the form of a volume, with undefined contents.
	 *
	 * @param extent The extent N of the volume. Positive.
	 * @param guard The number G of guard planes.
	 *
	 * @throws std::bad_alloc If there is no memory for the form.
	 */
	prepared_slice_volume(std::size_t extent, std::size_t guard);

	/**
	 * @brief Write the form of a volume.
	 *
	 * @param volume The volume, at the stored voxel (0, 0, 0).
	 * @param strides The strides of the volume along z, y and x, in
	 * elements. Its extents are (N, N, N / 2 + 1).
	 * @param schedule The threads to spread the planes over.
	 */
	void fill(
		const complex_type *volume,
		const std::array<std::ptrdiff_t, 3> &strides,
		const loop_schedule &schedule
	);

	/**
	 * @brief Get the extent N of the volume.
	 *
	 * @return std::size_t The extent.
	 */
	std::size_t get_extent() const noexcept;

	/**
	 * @brief Get the number G of guard planes.
	 *
	 * @return std::size_t The number of planes.
	 */
	std::size_t get_guard() const noexcept;

	/**
	 * @brief Get the element of the voxel g = (0, 0, 0).
	 *
	 * The voxel g is at `get_origin() + g_z * get_plane_stride() + g_y *
	 * get_row_stride() + g_x`, for g in the form.
	 *
	 * @return const complex_type* The element.
	 */
	const complex_type* get_origin() const noexcept;

	/**
	 * @brief Get the distance between two rows of the form.
	 *
	 * @return std::ptrdiff_t The distance, in elements.
	 */
	std::ptrdiff_t get_row_stride() const noexcept;

	/**
	 * @brief Get the distance between two planes of the form.
	 *
	 * @return std::ptrdiff_t The distance, in elements.
	 */
	std::ptrdiff_t get_plane_stride() const noexcept;

	/**
	 * @brief Check whether a box of voxels lies in the form.
	 *
	 * @param first The first voxel of the box along x, y and z.
	 * @param size The number of voxels of the box along each axis.
	 * @return true Every voxel of the box is in the form.
	 */
	bool contains(
		const std::array<std::ptrdiff_t, 3> &first,
		std::ptrdiff_t size
	) const noexcept;

private:
	std::size_t m_extent;
	std::ptrdiff_t m_half;
	std::ptrdiff_t m_guard;
	std::ptrdiff_t m_width;
	std::ptrdiff_t m_height;
	// NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays)
	std::unique_ptr<T[]> m_data;

	void fill_row(
		complex_type *row,
		const complex_type *volume,
		const std::array<std::ptrdiff_t, 3> &strides,
		const complex_type *phases,
		std::ptrdiff_t g_y,
		std::ptrdiff_t g_z
	) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "prepared_slice_volume.inl"
