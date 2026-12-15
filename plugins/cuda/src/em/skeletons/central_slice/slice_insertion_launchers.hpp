// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../loops/device_core.hpp"

#include <rexlib/backends/portable/annotations.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/ops/parameters/gridding_profile.hpp>

#include <cstddef>
#include <cstdint>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

class device_profile;

/// The most inputs an insertion takes: the two accumulators, the slices,
/// the transforms, the shifts, their weights, the radial weights and what
/// a sample weight reads.
constexpr std::size_t max_insertion_inputs = 10;

/// The voxels along each axis of a tile of the gather.
constexpr std::int32_t insertion_tile_edge = 8;

/// The threads of a block of either stage.
constexpr std::int32_t insertion_block_size = 256;

/**
 * @brief Where the arrays of the prepared slices of a run lie in its
 * scratch, for entries of a real type.
 *
 * Each array starts on a multiple of 256 bytes: the geometries, then the
 * numerators (real and imaginary parts interleaved), the denominators, the
 * row bases and the flags of the inserted shells.
 */
struct slice_insertion_scratch
{
	std::int64_t geometries;
	std::int64_t values;
	std::int64_t weights;
	std::int64_t row_bases;
	std::int64_t shells;
	/// The bytes of the whole.
	std::int64_t size;
	/// The elements of a slice's stored half, n (n / 2 + 1).
	std::int64_t slice_size;
	/// The bytes of the shell flags of an entry, n / 2 + 1 rounded up to
	/// 8.
	std::int64_t shell_stride;
};

/**
 * @brief Lay out the scratch of a run.
 *
 * @param slice_extent The extent n of the slices.
 * @param entry_count The entries of the run: accumulators times slices.
 * @param real_size The size of the real type.
 * @param geometry_size The size of a slice's geometry.
 * @return slice_insertion_scratch The layout.
 */
REXLIB_PORTABLE_FUNCTION inline
slice_insertion_scratch make_slice_insertion_scratch(
	std::int64_t slice_extent,
	std::int64_t entry_count,
	std::int64_t real_size,
	std::int64_t geometry_size
) noexcept
{
	const auto align = [] (std::int64_t bytes)
	{
		return (bytes + 255) / 256 * 256;
	};
	const auto h = slice_extent / 2 + 1;
	slice_insertion_scratch result{};
	result.slice_size = slice_extent * h;
	result.shell_stride = (h + 7) / 8 * 8;
	result.geometries = 0;
	result.values = align(entry_count * geometry_size);
	result.weights =
		result.values + align(entry_count * result.slice_size * 2 * real_size);
	result.row_bases =
		result.weights + align(entry_count * result.slice_size * real_size);
	result.shells =
		result.row_bases + align(entry_count * slice_extent * 3 * real_size);
	result.size = result.shells + align(entry_count * result.shell_stride);
	return result;
}

/**
 * @brief The operands of an insertion and where its batch places them, as
 * both stages read them.
 *
 * The offsets are in bytes: a row of the kept group per accumulator pair,
 * holding every input and then the two outputs, and a row of every other
 * group holding every input.
 */
struct slice_insertion_operands
{
	/// The inputs, at the start of their buffers.
	const char *inputs[max_insertion_inputs];
	/// The two outputs, at the start of their buffers.
	char *outputs[2];
	/// The cores of the inputs, strides in bytes.
	device_core input_cores[max_insertion_inputs];
	/// The cores of the outputs, strides in bytes.
	device_core output_cores[2];
	/// The offsets of every group, one table.
	const std::int64_t *offsets;
	/// Where the rows of the kept group, the slices, the images and the
	/// shifts start among the offsets.
	std::int64_t kept_start;
	std::int64_t slice_start;
	std::int64_t image_start;
	std::int64_t shift_start;
	/// The inputs of the insertion.
	std::int32_t input_count;
	/// The slices of an accumulator pair, the images of a slice and the
	/// shifts of an image.
	std::int64_t slice_count;
	std::int64_t image_count;
	std::int64_t shift_count;
	/// The extents n and N.
	std::int32_t slice_extent;
	std::int32_t volume_extent;
};

/**
 * @brief A run of slices: the same slices of every accumulator pair of a
 * launch.
 */
struct slice_insertion_run
{
	/// The scratch of the run.
	char *scratch;
	/// The first accumulator pair of the launch.
	std::int64_t first_kept;
	/// The accumulator pairs of the launch.
	std::int64_t kept_count;
	/// The first slice of the run, of each pair.
	std::int64_t first_slice;
	/// The slices of the run, of each pair.
	std::int64_t slice_count;
};

/**
 * @brief The window of an insertion, as the gather places with it.
 */
struct slice_insertion_window
{
	/// The Kaiser-Bessel table in the real type, on the device; null for
	/// the other windows.
	const void *table;
	/// The steps of the table.
	std::int32_t step_count;
	/// Steps per voxel.
	double scale;
	/// The half-width, in voxels.
	double half_width;
	/// The voxels a sample is placed on along an axis.
	std::int32_t tap_count;
	/// How far from a sample along an axis those voxels lie: the tap count
	/// less the half-width.
	double reach;
};

/**
 * @brief Prepare the slices of a run into its scratch.
 */
using slice_insertion_prepare_launcher = void (*)(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_insertion_operands &operands,
	const slice_insertion_run &run,
	const slice_insertion_window &window,
	const void *parameters
);

/**
 * @brief Gather the prepared slices of a run into the outputs.
 *
 * @param from_accumulators Whether the voxels start from the accumulators
 * or from the outputs, which earlier runs wrote.
 */
using slice_insertion_gather_launcher = void (*)(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_insertion_operands &operands,
	const slice_insertion_run &run,
	const slice_insertion_window &window,
	bool from_accumulators
);

/**
 * @brief The gathers, shared by the insertions.
 */
struct slice_insertion_gather_launchers
{
	/**
	 * @brief Find the gather of a window, a real type and a parity of N.
	 *
	 * @return slice_insertion_gather_launcher The gather; null if there is
	 * none.
	 */
	static slice_insertion_gather_launcher find(
		em::gridding_profile profile,
		numerical_type real_type,
		bool even
	) noexcept;

	/**
	 * @brief Get the size of a slice's geometry in a real type.
	 */
	static std::size_t get_geometry_size(numerical_type real_type) noexcept;
};

} // namespace cuda
} // namespace rexlib
