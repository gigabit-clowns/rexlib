// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <memory>

namespace rexlib
{

/**
 * @brief Base for the builder of the programs of an operation that is
 * declared by rules.
 *
 * It answers the program_builder interface from the rules of the operation.
 * It is suitable when the base builder is, the operand counts are those of
 * the operation, every operand has at least the axes of its core in the
 * shape rule, and the type rule resolves the operand element types to ones
 * the backend supports. It builds by resolving the element types and asking
 * the derived builder for a plan and then for a program.
 *
 * The derived builder provides:
 *
 * @code
 * // The description of the iteration, settled once per program. Any type.
 * Plan make_plan(
 *     const Op &operation,
 *     span<const operand_descriptor> output_descriptors,
 *     span<const operand_descriptor> input_descriptors
 * ) const;
 *
 * // The program, for one resolved set of element types. The plan is passed
 * // by mutable reference so that it can be moved from.
 * template <typename... Outs, typename... Ins>
 * std::shared_ptr<program> make_program(
 *     const Op &operation,
 *     Plan &plan,
 *     type_list<Outs...> output_element_types,
 *     type_list<Ins...> input_element_types,
 *     command_queue &queue,
 *     program_cache *cache
 * ) const;
 * @endcode
 *
 * @tparam Derived The builder deriving from this.
 * @tparam Base The program_builder this derives from, default
 * constructible. Its get_suitability says whether the backend can serve
 * the operands and the queue at all.
 * @tparam Op The operation. Its `type_rule_type` and `shape_rule_type` are
 * the rules it is declared by.
 * @tparam Support Predicate instantiated as `Support<Pivots...>` over the
 * element types the type rule resolves its pivots to. It says which of the
 * combinations the operation admits the backend can execute.
 */
template <
	typename Derived,
	typename Base,
	typename Op,
	template <typename...> class Support = rule_always_supported
>
class rule_program_builder
	: public Base
{
public:
	rule_program_builder() = default;
	rule_program_builder(const rule_program_builder &other) = delete;
	rule_program_builder(rule_program_builder &&other) = delete;
	~rule_program_builder() override = default;

	rule_program_builder& operator=(
		const rule_program_builder &other
	) = delete;
	rule_program_builder& operator=(rule_program_builder &&other) = delete;

	operation_id get_operation_id() const noexcept override;

	backend_priority get_suitability(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue
	) const override;

	/**
	 * @brief Build the program, as program_builder::build describes.
	 *
	 * @pre The operands are as many as the operation's, as its signature
	 * guarantees for every operand set program_service builds for.
	 */
	std::shared_ptr<program> build(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue,
		program_cache *cache
	) const override;

private:
	using type_dispatch_type =
		rule_type_dispatch<typename Op::type_rule_type, Support>;

	/**
	 * @brief Get this builder as the type deriving from it.
	 *
	 * @return const Derived& This.
	 */
	const Derived& get_derived() const noexcept;

	/**
	 * @brief Get the number of axes a shape rule fixes for each core.
	 *
	 * @tparam Cores The core dimensions of the operands.
	 * @return std::array<std::size_t, sizeof...(Cores)> One count per core.
	 */
	template <typename... Cores>
	static std::array<std::size_t, sizeof...(Cores)> get_core_ranks(
		type_list<Cores...> cores
	) noexcept;

	/**
	 * @brief Check that every operand has at least the axes of its core.
	 *
	 * @param descriptors The operand descriptors.
	 * @param core_ranks The number of axes the shape rule fixes for the
	 * core of each operand.
	 * @return bool True if no operand has fewer axes than its core.
	 */
	template <std::size_t Count>
	static bool reaches_core_ranks(
		span<const operand_descriptor> descriptors,
		const std::array<std::size_t, Count> &core_ranks
	) noexcept;

	/**
	 * @brief Copy the data type of every operand descriptor into an array.
	 *
	 * @param types Receives the data types.
	 * @param descriptors The operand descriptors, as many as @p types
	 * holds.
	 */
	template <std::size_t Count>
	static void extract_data_types(
		std::array<numerical_type, Count> &types,
		span<const operand_descriptor> descriptors
	) noexcept;
};

} // namespace rexlib

#include "rule_program_builder.inl"
