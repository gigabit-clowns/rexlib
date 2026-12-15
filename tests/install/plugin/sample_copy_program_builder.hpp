// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "sample_int32_support.hpp"
#include "sample_program_builder.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/ops/assignment/copy_operation.hpp>

#include <memory>

namespace sample
{

/**
 * @brief What the copy program is built from.
 */
struct sample_copy_plan
{
	/// The layout of the destination.
	rexlib::strided_layout destination;

	/// The descriptor of the source.
	rexlib::operand_descriptor source;
};

/**
 * @brief Builds the sample backend's program for copy between one
 * dimensional operands of int32 with the same extent.
 *
 * It shows how a builder keeps what a program makes of an input: the packed
 * elements of the source live in the program cache, and the program packs
 * them again only when the source holds other contents.
 */
class sample_copy_program_builder final
	: public rexlib::rule_program_builder<
		sample_copy_program_builder,
		sample_program_builder,
		rexlib::ops::copy_operation,
		sample_int32_support
	>
{
public:
	rexlib::backend_priority get_suitability(
		const rexlib::operation &operation,
		rexlib::span<const rexlib::operand_descriptor> output_descriptors,
		rexlib::span<const rexlib::operand_descriptor> input_descriptors,
		rexlib::command_queue &queue
	) const override;

	/**
	 * @brief Plan the program.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptor of the destination.
	 * @param input_descriptors The descriptor of the source.
	 * @return sample_copy_plan The plan.
	 */
	sample_copy_plan make_plan(
		const rexlib::ops::copy_operation &operation,
		rexlib::span<const rexlib::operand_descriptor> output_descriptors,
		rexlib::span<const rexlib::operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program.
	 *
	 * @tparam Out The element type of the destination.
	 * @tparam In The element type of the source.
	 * @param operation The operation.
	 * @param plan The plan.
	 * @param output_element_types The element type of the destination.
	 * @param input_element_types The element type of the source.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache, where the packed elements of the
	 * source are kept. Without one, every program packs them.
	 * @return std::shared_ptr<rexlib::program> The program.
	 */
	template <typename Out, typename In>
	std::shared_ptr<rexlib::program> make_program(
		const rexlib::ops::copy_operation &operation,
		sample_copy_plan &plan,
		rexlib::type_list<Out> output_element_types,
		rexlib::type_list<In> input_element_types,
		rexlib::command_queue &queue,
		rexlib::program_cache *cache
	) const;

private:
	/**
	 * @brief Build the program from a plan.
	 *
	 * @param plan The plan.
	 * @param cache The program cache, or null.
	 * @return std::shared_ptr<rexlib::program> The program.
	 */
	static std::shared_ptr<rexlib::program> make_copy_program(
		sample_copy_plan &plan,
		rexlib::program_cache *cache
	);
};

} // namespace sample

#include "sample_copy_program_builder.inl"
