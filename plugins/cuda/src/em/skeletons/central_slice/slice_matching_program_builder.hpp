// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "slice_matching_launchers.hpp"
#include "slice_matching_layout.hpp"
#include "slice_matching_program.hpp"

#include "../../../config.hpp"
#include "../../../dispatch/cuda_program_builder.hpp"
#include "../../../loops/device_core.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace rexlib
{

class command_queue;
class slice_matching_layout_plan;
class program;
class program_cache;

namespace cuda
{

/**
 * @brief What cuts a matching: into the parts of a slice and into runs.
 */
struct slice_matching_limits
{
	/// The samples of a slice a block sums in the real type of the
	/// operands, a multiple of slice_matching_layout::sample_stride.
	std::size_t part_samples = REXLIB_CUDA_SLICE_MATCHING_PART_SAMPLES;
	/// The bytes of scratch past which the hypotheses are taken in runs.
	std::size_t scratch_bytes = REXLIB_CUDA_SLICE_MATCHING_SCRATCH_BYTES;
};

/**
 * @brief What the builder of a slice matching derives from the operands of
 * a batch, before a device is known.
 */
struct slice_matching_build
{
	/// The operands, but for their pointers and their tables.
	slice_matching_operands operands;
	/// Which input of the matching is which.
	slice_matching_inputs inputs;
	/// The stages of the statistic for the real type.
	const slice_matching_statistic_stages *statistic;
	/// The offsets of every group, in bytes for the columns that count
	/// samples.
	std::vector<std::int64_t> offsets;
	/// The offset of each element of the radial weights, in bytes.
	std::vector<std::int64_t> radial_offsets;
	/// The operand of the volumes.
	operand_descriptor volume;
	/// Where each volume starts in its operand, in bytes.
	std::vector<std::int64_t> volume_offsets;
	/// A volume.
	device_core volume_core;
	/// The runs. None without hypotheses.
	std::vector<slice_matching_program_run> runs;
	/// The scratch of the largest run and of the launch.
	slice_matching_scratch_sizes scratch;
	/// The real type of the operands.
	numerical_type real_type;
	/// Whether the grids of the stages hold a slice of the extent.
	bool fits_grids;
};

/**
 * @brief Derive the build of a matching from its plan.
 *
 * A batch without hypotheses has no runs: its scores, if it has any, are
 * the scores to add to.
 *
 * @param plan The plan of the batch.
 * @param statistic The statistic of the matching.
 * @param output_descriptors The descriptor of the scores.
 * @param input_descriptors The descriptors of the inputs.
 * @param limits What cuts the matching: those of the configuration, but
 * in a test.
 * @return slice_matching_build The build.
 *
 * @pre There are one or two outputs.
 * @throws std::invalid_argument If the statistic has no stages for the real
 * type of the first output.
 */
slice_matching_build make_slice_matching_build(
	const slice_matching_layout_plan &plan,
	const slice_matching_statistic &statistic,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	const slice_matching_limits &limits = slice_matching_limits()
);

/**
 * @brief Tell whether the device program takes a matching.
 *
 * It does not when the window weighs more voxels along an axis than
 * REXLIB_CUDA_MAX_WINDOW_TAPS, when a volume has no prepared form, or
 * when a slice has more samples than the grids of the stages take.
 *
 * @param window The window.
 * @param build The build of the batch.
 */
bool can_match_slices(
	const em::gridding_window &window,
	const slice_matching_build &build
);

/**
 * @brief Make the program of a matching.
 *
 * The slices are extracted with the weights of the hardware's linear
 * filter when can_use_coarse_weights says the device can, and with those
 * of the window otherwise.
 *
 * @param window The window the slices are extracted with.
 * @param precision The precision of the weights the operation asks for.
 * @param build The build of the batch.
 * @param rows The row side of the matching, which holds its transfer.
 * @param parameters What the host derived from the operation for the
 * transfer.
 * @param queue The queue of the device.
 * @param cache Where the tables and the prepared volumes are kept. May be
 * null.
 * @return std::shared_ptr<program> The program.
 */
std::shared_ptr<program> make_slice_matching_program(
	const em::gridding_window &window,
	em::weight_precision precision,
	slice_matching_build &build,
	slice_matching_rows_launcher rows,
	std::vector<unsigned char> parameters,
	command_queue &queue,
	program_cache *cache
);

/**
 * @brief Builds the program of a slice matching: an operation that adds,
 * for every hypothesis of a batch, an image with an orientation and a
 * shift, a statistic of how the image matches the slice of the
 * orientation.
 *
 * @tparam Op The operation, which has a window (get_window) and the
 * precision of its weights (get_weight_precision).
 * @tparam Transfer The transfer of an image: what the host derives from
 * the operation (parameters_type, make_parameters) and what gives c at a
 * frequency for an image (image_state). See ctf_transfer.
 * @tparam Statistic Which input is which (inputs), the mark of a
 * hypothesis that adds nothing (skipping_mark) and what finds its stages
 * (find). See slice_likelihood_statistic.
 * @tparam RowsLaunchers Finds the row side of a real type, which the
 * launch table of the operation instantiates with the transfer. See
 * launch_slice_matching_rows.
 */
template <
	typename Op,
	typename Transfer,
	typename Statistic,
	typename RowsLaunchers
>
class slice_matching_program_builder final
	: public rule_program_builder<
		slice_matching_program_builder<Op, Transfer, Statistic, RowsLaunchers>,
		cuda_program_builder,
		Op
	>
{
public:
	slice_matching_program_builder() = default;

	backend_priority get_suitability(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue
	) const override;

	/**
	 * @brief Derive the build of a batch.
	 */
	slice_matching_build make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Make the program of a build.
	 */
	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op &operation,
		slice_matching_build &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;

private:
	using base_type = rule_program_builder<
		slice_matching_program_builder<Op, Transfer, Statistic, RowsLaunchers>,
		cuda_program_builder,
		Op
	>;
};

} // namespace cuda
} // namespace rexlib

#include "slice_matching_program_builder.inl"
