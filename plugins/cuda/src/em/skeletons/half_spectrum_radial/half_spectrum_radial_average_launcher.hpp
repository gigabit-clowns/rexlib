// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../loops/flat_layout.hpp"
#include "../../../loops/launch_geometry.hpp"

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_frequencies.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief What the kernels of a radial average take of the half spectra,
 * the same at every launch.
 *
 * Plain, so that a `.cpp` makes it and a `.cu` reads it.
 *
 * @tparam Inputs Number of half spectra, all of the same extents.
 */
template <std::size_t Inputs>
struct half_spectrum_radial_average_geometry
{
	/// The frequencies of the signal, of N samples along each axis.
	portable::half_spectrum_frequencies frequencies;

	/// How the rows of a half spectrum are cut into slabs.
	portable::half_spectrum_slabs slabs;

	/// The strides of each half spectrum along its core axes, in bytes: two
	/// for an image, three for a volume.
	std::array<std::array<std::int64_t, 3>, Inputs> spectrum_strides;

	/// The stride of the averages, in bytes.
	std::int64_t average_stride;
};

/**
 * @brief The sums a slab of one batch element leaves in scratch for one
 * shell.
 *
 * @tparam Sum What the tally of the average keeps of a shell.
 */
template <typename Sum>
struct half_spectrum_shell_partial
{
	/// The sum of the elements of the shell within the slab, each times its
	/// multiplicity, in the order of the CPU.
	Sum sum;

	/// The number of frequencies those elements stand for.
	std::uint64_t count;
};

/**
 * @brief Sum every slab of a group of batch elements into scratch, one
 * thread for each batch element, slab and shell, adjacent threads taking
 * adjacent shells.
 *
 * @tparam Inputs Number of half spectra.
 * @param stream The stream the work is issued on.
 * @param geometry The geometry of the launch, over the batch elements of
 * the group times the slabs times the shells.
 * @param layout Where each batch element is: its averages, then its half
 * spectra.
 * @param spectrum_geometry What the kernel takes of the half spectra.
 * @param first_batch The first batch element of the group.
 * @param batch_count The batch elements of the group.
 * @param partials Receives a @ref half_spectrum_shell_partial for each
 * batch element of the group, slab and shell, in that order.
 * @param spectra The start of the buffer of each half spectrum.
 *
 * @throws error If the launch fails.
 */
template <std::size_t Inputs>
using half_spectrum_slab_sum_signature = void (
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<Inputs + 1> &layout,
	const half_spectrum_radial_average_geometry<Inputs> &spectrum_geometry,
	std::uint64_t first_batch,
	std::uint64_t batch_count,
	void *partials,
	const std::array<const void*, Inputs> &spectra
);

/**
 * @brief Add the slabs of a group of batch elements in order and store
 * their averages, one thread for each batch element and shell.
 *
 * @tparam Inputs Number of half spectra.
 * @param stream The stream the work is issued on.
 * @param geometry The geometry of the launch, over the batch elements of
 * the group times the shells.
 * @param layout Where each batch element is: its averages, then its half
 * spectra.
 * @param spectrum_geometry What the kernel takes of the half spectra.
 * @param first_batch The first batch element of the group.
 * @param batch_count The batch elements of the group.
 * @param average The start of the buffer of the averages.
 * @param partials What @ref half_spectrum_slab_sum_signature left.
 *
 * @throws error If the launch fails.
 */
template <std::size_t Inputs>
using half_spectrum_slab_fold_signature = void (
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<Inputs + 1> &layout,
	const half_spectrum_radial_average_geometry<Inputs> &spectrum_geometry,
	std::uint64_t first_batch,
	std::uint64_t batch_count,
	void *average,
	const void *partials
);

/**
 * @brief The launches of a radial average over elements of one type.
 *
 * Plain, so that a `.cu` makes it and a `.cpp` reads it.
 *
 * @tparam Inputs Number of half spectra.
 */
template <std::size_t Inputs>
struct half_spectrum_radial_average_launcher
{
	/// The bytes of a @ref half_spectrum_shell_partial. Zero where there is
	/// no launcher.
	std::size_t partial_size;

	/// The first launch. Null where there is no launcher.
	half_spectrum_slab_sum_signature<Inputs> *sum_slabs;

	/// The second launch. Null where there is no launcher.
	half_spectrum_slab_fold_signature<Inputs> *fold_slabs;
};

/**
 * @brief The launchers of a radial average, one for each element type of
 * the pivot, in the order of numerical_type, with no launch functions where
 * the type rule does not admit the type.
 *
 * @tparam Inputs Number of half spectra.
 */
template <std::size_t Inputs>
using half_spectrum_radial_average_launch_table = std::array<
	half_spectrum_radial_average_launcher<Inputs>,
	static_cast<std::size_t>(numerical_type::count)
>;

} // namespace cuda
} // namespace rexlib
