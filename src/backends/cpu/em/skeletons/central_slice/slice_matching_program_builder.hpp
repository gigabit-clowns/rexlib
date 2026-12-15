// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "slice_matching_functor.hpp"

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <backends/cpu/em/skeletons/central_slice/prepared_volume_plan.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/span.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Builds the program of a slice matching.
 *
 * @tparam Op The operation. Its shape rule gives the core of each input.
 * @tparam Transfer The transfer of an image. See ctf_transfer.
 * @tparam Statistic The statistic of the hypotheses. See
 * slice_score_statistic.
 */
template <typename Op, typename Transfer, typename Statistic>
class slice_matching_program_builder final
	: public rule_program_builder<
		slice_matching_program_builder<Op, Transfer, Statistic>,
		cpu_program_builder,
		Op,
		rule_always_supported
	>
{
public:
	slice_matching_program_builder() noexcept = default;

	prepared_volume_plan<slice_matching_layout_plan> make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program running the matching.
	 *
	 * @tparam Outs Element types of the outputs.
	 * @tparam Ins Element types of the inputs.
	 * @param operation The operation.
	 * @param plan The planned iteration, moved from.
	 * @param output_element_types Element types of the outputs.
	 * @param input_element_types Element types of the inputs.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache holding the prepared volumes, or null
	 * for prepared volumes of the program's own.
	 * @return std::shared_ptr<program> The program.
	 */
	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op &operation,
		prepared_volume_plan<slice_matching_layout_plan> &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;
};

} // namespace cpu
} // namespace rexlib

#include "slice_matching_program_builder.inl"
