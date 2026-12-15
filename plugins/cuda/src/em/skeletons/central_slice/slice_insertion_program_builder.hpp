// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "slice_insertion_launchers.hpp"

#include "../../../dispatch/cuda_program_builder.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace rexlib
{

class command_queue;
class slice_insertion_layout_plan;
class program;
class program_cache;

namespace cuda
{

/**
 * @brief What a build of an insertion settles: its operands as the stages
 * read them, and the offsets of its batch.
 */
struct slice_insertion_build
{
	/// The operands, but for their pointers.
	slice_insertion_operands operands;
	/// The offsets of every group, in bytes.
	std::vector<std::int64_t> offsets;
	/// The accumulator pairs.
	std::int64_t kept_count;
};

/**
 * @brief Describe an insertion's operands to its stages.
 *
 * @param plan The plan of the insertion.
 * @param output_descriptors The outputs.
 * @param input_descriptors The inputs.
 * @return slice_insertion_build The operands and the offsets.
 * @throws std::invalid_argument If the insertion has more inputs than
 * max_insertion_inputs.
 */
slice_insertion_build make_slice_insertion_build(
	const slice_insertion_layout_plan &plan,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
);

/**
 * @brief Whether the device stages take an insertion: a window of at most
 * REXLIB_CUDA_MAX_WINDOW_TAPS voxels along an axis, and slices whose
 * stored half the prepare stage takes in 65535 blocks.
 */
bool can_insert_slices(
	const em::gridding_window &window,
	const slice_insertion_build &build
);

/**
 * @brief Build the program of an insertion, for its real type.
 *
 * @param window The window.
 * @param build The operands and the offsets, moved from.
 * @param real_type The real type of the operands.
 * @param prepare The prepare stage of the insertion, for that type.
 * @param parameters The parameters of its sample weight, as bytes.
 * @param queue The queue the program is built for.
 * @param cache The program cache, or null.
 * @return std::shared_ptr<program> The program.
 */
std::shared_ptr<program> make_slice_insertion_program(
	const em::gridding_window &window,
	slice_insertion_build &build,
	numerical_type real_type,
	slice_insertion_prepare_launcher prepare,
	std::vector<unsigned char> parameters,
	command_queue &queue,
	program_cache *cache
);

/**
 * @brief Builds the programs that insert slices on a device.
 *
 * It declines what @ref can_insert_slices declines.
 *
 * @tparam Op The operation. Its shape rule gives the core of each input.
 * @tparam SampleWeight The weights of a sample, on the device.
 * @tparam PrepareLaunchers Its prepare stages: a static
 * `find(numerical_type)` giving the stage of a real type.
 */
template <typename Op, typename SampleWeight, typename PrepareLaunchers>
class slice_insertion_program_builder final
	: public rule_program_builder<
		slice_insertion_program_builder<Op, SampleWeight, PrepareLaunchers>,
		cuda_program_builder,
		Op
	>
{
public:
	slice_insertion_program_builder() = default;

	backend_priority get_suitability(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue
	) const override;

	slice_insertion_build make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op &operation,
		slice_insertion_build &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;

private:
	using base_type = rule_program_builder<
		slice_insertion_program_builder<Op, SampleWeight, PrepareLaunchers>,
		cuda_program_builder,
		Op
	>;
};

} // namespace cuda
} // namespace rexlib

#include "slice_insertion_program_builder.inl"
