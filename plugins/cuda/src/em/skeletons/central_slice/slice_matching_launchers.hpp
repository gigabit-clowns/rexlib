// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "slice_matching_layout.hpp"
#include "slice_samples.hpp"
#include "slice_window_arguments.hpp"

#include "../../../loops/device_core.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_profile.hpp>

#include <cstddef>
#include <cstdint>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

class device_profile;

/**
 * @brief What every stage of a slice matching reads: the operands, the
 * tables and the layout of the matching.
 *
 * The pointers of the operands and of the textures are set at each launch.
 * The offsets of the table are in bytes for its first
 * slice_matching_sample_column_count columns.
 *
 * @see slice_matching_layout
 */
struct slice_matching_operands
{
	/// The marks of the hypotheses.
	const char *mark;
	/// The accumulators, null past the last.
	const char *accumulators[slice_matching_max_outputs];
	/// The outputs, null past the last.
	char *outputs[slice_matching_max_outputs];
	const char *image;
	/// The parameters of the transfer of an image, or null.
	const char *transfer;
	const char *radial;
	const char *shift;
	const char *transform;
	/// The textures of the prepared volumes: per volume, point and then
	/// linear.
	const cudaTextureObject_t *textures;

	device_core accumulator_cores[slice_matching_max_outputs];
	device_core output_cores[slice_matching_max_outputs];
	device_core image_core;
	device_core transfer_core;
	device_core radial_core;
	device_core shift_core;
	device_core transform_core;

	/// The table of offsets, a row of slice_matching_column_count values
	/// per element of each group.
	const std::int64_t *offsets;
	/// The offset, in bytes, of each element of the radial weights.
	const std::int64_t *radial_offsets;
	/// The samples of a slice, by shell, padded to whole strides.
	const slice_sample *samples;
	/// Per shell, the samples up to it.
	const std::int32_t *shell_ends;

	/// Where the rows of each group start in the table.
	std::int64_t starts[4];
	/// The elements of each group.
	std::int64_t counts[4];
	/// The reduced elements of each group per kept one.
	std::int64_t reduced_counts[4];
	/// The step between the reduced elements of each group whose marks may
	/// differ.
	std::int64_t mark_steps[4];
	/// The mark of a hypothesis that adds nothing.
	double skipping_mark;
	std::int64_t radial_count;
	/// The images among which row groups form.
	std::int64_t image_span;
	/// The row groups of a span.
	std::int64_t span_row_groups;
	/// The images of a row group.
	std::int32_t row_group_images;
	std::int32_t tile_rows;
	std::int32_t tile_columns;
	std::int32_t sample_count;
	std::int32_t padded_sample_count;
	std::int32_t part_samples;
	std::int32_t part_count;
	std::int32_t slice_extent;
	std::int32_t volume_extent;
	/// Whether each row has phase tables of its own.
	std::int32_t row_phases;
	/// Whether the sums of an element are kept across runs.
	std::int32_t accumulates;
};

/**
 * @brief A run of a matching on a device: its ranges and its scratch.
 *
 * @see slice_matching_run
 * @see slice_matching_scratch_sizes
 */
struct slice_matching_device_run
{
	std::int64_t first_pairing;
	std::int64_t pairing_count;
	std::int64_t first_column;
	std::int64_t column_count;
	std::int64_t first_row_group;
	std::int64_t row_group_count;
	/// The images of its row groups.
	std::int64_t first_image;
	std::int64_t image_count;

	std::uint8_t *used;
	char *slice_states;
	char *slices;
	char *row_states;
	char *row_samples;
	char *row_weights;
	std::int32_t *row_ends;
	char *phases;
	std::uint8_t *live;
	std::uint8_t *flags;
	std::int32_t *lists;
	std::int32_t *counts;
	char *power_parts;
	char *cross_parts;
	double *column_sums;
	char *marks;
	double *mark_sums;
	double *terms;
	double *unit_shells;
	std::int32_t *last_shells;
	double *sums;
};

/// Issues a stage of a run on a stream.
using slice_matching_stage_launcher = void (*)(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run
);

/// Issues the extraction of the slices of a run on a stream.
using slice_matching_extract_launcher = void (*)(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run,
	const slice_window_arguments &window
);

/**
 * @brief Issues the row side of a run on a stream: per image and sample,
 * what the product and the power read.
 *
 * @param parameters What the host derived from the operation for the
 * transfer.
 */
using slice_matching_rows_launcher = void (*)(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run,
	const void *parameters
);

/**
 * @brief The stages of a matching that its statistic, its transfer and its
 * window do not change, for a real type.
 */
struct slice_matching_stages
{
	/// The last shell of each element of the radial weights and the
	/// widest, once a launch. Reads no range of the run.
	slice_matching_stage_launcher shells;
	/// The slices of the run a hypothesis uses, over every row.
	slice_matching_stage_launcher uses;
	/// The phase tables: of the shifts, once a launch, or of the rows of
	/// the run.
	slice_matching_stage_launcher phases;
};

/**
 * @brief The stages of the statistic of a matching, for a real type: what
 * turns the slices and the rows of a run into the outputs.
 */
struct slice_matching_statistic_stages
{
	/// What the statistic asks of the runs.
	slice_matching_run_rules runs;
	/// What the hypotheses of a run add, once its slices, its rows and its
	/// phase tables are ready: the outputs of the elements of the run, or
	/// their sums.
	slice_matching_stage_launcher run;
	/// The outputs from the sums kept across runs. Reads no range of the
	/// run.
	slice_matching_stage_launcher finish;
};

/**
 * @brief A statistic of a slice matching, as its skeleton takes it.
 *
 * @see slice_likelihood_statistic
 * @see slice_shell_statistic
 */
struct slice_matching_statistic
{
	/// Which input is which.
	slice_matching_inputs inputs;
	/// The mark of a hypothesis that adds nothing.
	double skipping_mark;
	/// Finds the stages of a real type: null for a type without them.
	const slice_matching_statistic_stages* (*find)(
		numerical_type real_type
	) noexcept;
};

/**
 * @brief The launch tables of the stages of a slice matching.
 */
struct slice_matching_launchers
{
	/**
	 * @brief Find the stages of a real type.
	 *
	 * @return const slice_matching_stages* The stages, or null for a type
	 * that has none.
	 */
	static const slice_matching_stages* find(
		numerical_type real_type
	) noexcept;

	/**
	 * @brief Find the extraction of a window.
	 *
	 * @param real_type The real type of the samples.
	 * @param profile The kind of window.
	 * @param tap_count The voxels it weighs along each axis.
	 * @return slice_matching_extract_launcher The launcher, or null.
	 */
	static slice_matching_extract_launcher find_extract(
		numerical_type real_type,
		em::gridding_profile profile,
		std::size_t tap_count
	) noexcept;

	/**
	 * @brief Get the extraction of the linear window with coarse weights,
	 * in single precision.
	 *
	 * It reads the volume with the weights of the hardware's linear
	 * filter: only for a device that passed coarse_weight_probe.
	 */
	static slice_matching_extract_launcher get_coarse_extract() noexcept;
};

} // namespace cuda
} // namespace rexlib
