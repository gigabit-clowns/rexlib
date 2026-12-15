// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../dispatch/cuda_program_builder.hpp"
#include "../../../skeletons/core_map/core_map_plan.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/projection/extract_slices_operation.hpp>

#include <memory>

namespace rexlib
{

class command_queue;
class program;
class program_cache;

namespace cuda
{

/**
 * @brief What a build of an extraction settles: the plan of the core map,
 * and the volume operand as the build was given it, with no stamp.
 */
struct slice_extraction_plan
{
	/// The plan of the core map.
	core_map_plan map;
	/// The volume operand.
	operand_descriptor volume;
};

/**
 * @brief Builds the programs that extract slices on a device.
 *
 * It declines a window of more than REXLIB_CUDA_MAX_WINDOW_TAPS voxels
 * along an axis, whose voxels the prepared volume does not hold, and a
 * volume whose prepared form has 2^32 elements or more.
 */
class slice_extraction_program_builder final
	: public rule_program_builder<
		slice_extraction_program_builder,
		cuda_program_builder,
		em::extract_slices_operation
	>
{
public:
	slice_extraction_program_builder() = default;

	backend_priority get_suitability(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue
	) const override;

	slice_extraction_plan make_plan(
		const em::extract_slices_operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const em::extract_slices_operation &operation,
		slice_extraction_plan &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;

private:
	using base_type = rule_program_builder<
		slice_extraction_program_builder,
		cuda_program_builder,
		em::extract_slices_operation
	>;

	std::shared_ptr<program> make_program(
		const em::extract_slices_operation &operation,
		slice_extraction_plan &plan,
		numerical_type real_type,
		std::size_t type_index,
		command_queue &queue,
		program_cache *cache
	) const;
};

} // namespace cuda
} // namespace rexlib

#include "slice_extraction_program_builder.inl"
