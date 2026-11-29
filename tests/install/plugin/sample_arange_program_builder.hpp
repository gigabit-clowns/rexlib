// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "sample_program_builder.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/ops/creation/arange_operation.hpp>

#include <cstdint>
#include <memory>
#include <type_traits>

namespace sample
{

/**
 * @brief Support predicate of the sample backend: it computes in int32
 * alone.
 */
template <typename... Types>
struct sample_int32_support;

template <typename T>
struct sample_int32_support<T>
	: std::is_same<T, std::int32_t>
{
};

/**
 * @brief Builds the sample backend's program for arange into int32 on host
 * accessible memory.
 */
class sample_arange_program_builder final
	: public rexlib::rule_program_builder<
		sample_arange_program_builder,
		sample_program_builder,
		rexlib::ops::arange_operation,
		sample_int32_support
	>
{
public:
	/**
	 * @brief Plan the program: the layout of the output is all it needs.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptor of the output.
	 * @param input_descriptors No descriptors.
	 * @return rexlib::strided_layout The layout of the output.
	 */
	rexlib::strided_layout make_plan(
		const rexlib::ops::arange_operation &operation,
		rexlib::span<const rexlib::operand_descriptor> output_descriptors,
		rexlib::span<const rexlib::operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program.
	 *
	 * @tparam Out The element type of the output.
	 * @param operation The operation.
	 * @param plan The layout of the output.
	 * @param output_element_types The element type of the output.
	 * @param input_element_types No element types.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<rexlib::program> The program.
	 */
	template <typename Out>
	std::shared_ptr<rexlib::program> make_program(
		const rexlib::ops::arange_operation &operation,
		rexlib::strided_layout &plan,
		rexlib::type_list<Out> output_element_types,
		rexlib::type_list<> input_element_types,
		rexlib::command_queue &queue,
		rexlib::program_cache *cache
	) const;
};

} // namespace sample

#include "sample_arange_program_builder.inl"
