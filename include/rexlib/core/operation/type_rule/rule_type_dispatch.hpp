// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operation_descriptor.hpp>
#include <rexlib/core/operation/type_rule/type_rule_interpreter.hpp>
#include <rexlib/core/operation/type_rule/type_rule_operand_types.hpp>
#include <rexlib/core/operation/type_rule/type_rule_pivots_in_domain.hpp>
#include <rexlib/core/operation/type_rule/type_rule_resolution.hpp>
#include <rexlib/core/platform/attributes.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

namespace rexlib
{

class program;


/**
 * @brief Support predicate accepting every pivot type combination.
 *
 * Default predicate of rule_type_dispatch. A backend only needs its own
 * when it cannot execute something the operation itself allows.
 */
template <typename... Types>
struct rule_always_supported : std::true_type {};

/**
 * @brief Type dispatch driven by an operation's typing rule.
 *
 * Resolves the rule's pivots from the operand data types, dispatches over
 * the pivots alone, and derives each operand's element type by applying its
 * slot transform. Dispatching pivots rather than operands is what bounds
 * the number of instantiations by the pivot count instead of the operand
 * count: a rule with one free element type costs 16 instantiations no
 * matter how many operands it has.
 *
 * The rule is the operation's own declaration, so this policy restates
 * none of it. @p Support is for the separate question of what this backend
 * can execute, which is legitimately narrower than what the operation
 * allows.
 *
 * With a rule of alternatives, the pivots are those of the alternative the
 * operands follow, and each alternative is dispatched over its own.
 *
 * @tparam Rule The operand_type_rule to interpret, or the
 * type_rule_alternatives.
 * @tparam Support Predicate instantiated as Support<Pivots...> over the
 * resolved pivot element types, of whichever alternative they are. When it
 * rejects a combination the factory is not invoked, so its body is never
 * instantiated for that combination.
 */
template <
	typename Rule,
	template <typename...> class Support = rule_always_supported
>
class rule_type_dispatch
{
public:
	/**
	 * @brief Check whether this backend can serve the given operand types.
	 *
	 * Answers without throwing, so that a builder can report itself
	 * unsupported and let the program service try another backend, rather
	 * than an unsupported type combination surfacing as an error from deep
	 * inside program construction.
	 *
	 * @param output_types Runtime data type of each output operand.
	 * @param input_types Runtime data type of each input operand.
	 * @param operation_data_types The data types the operation supplies,
	 * for rules that read some. Empty otherwise.
	 * @return true The operand types resolve and are supported.
	 * @return false They do not.
	 */
	static bool is_supported(
		span<const numerical_type> output_types,
		span<const numerical_type> input_types,
		span<const numerical_type> operation_data_types =
			span<const numerical_type>()
	) noexcept;

	/**
	 * @brief Resolve the operand element types and invoke the factory.
	 *
	 * @param descriptor Description of the operation, used to name it and
	 * its operands when reporting a rejection.
	 * @param factory Program factory invoked as factory(output_types,
	 * input_types), where both arguments are type_list-s of the resolved
	 * element types.
	 * @param output_types Runtime data type of each output operand.
	 * @param input_types Runtime data type of each input operand.
	 * @param operation_data_types The data types the operation supplies.
	 * @return std::shared_ptr<program> The program built by the
	 * factory.
	 * @throws std::invalid_argument When the operand types do not resolve
	 * against the rule, or the resolved pivots are rejected by @p Support.
	 */
	template <typename F, std::size_t OutputCount, std::size_t InputCount>
	static std::shared_ptr<program> dispatch(
		const operation_descriptor &descriptor,
		F &&factory,
		const std::array<numerical_type, OutputCount> &output_types,
		const std::array<numerical_type, InputCount> &input_types,
		span<const numerical_type> operation_data_types =
			span<const numerical_type>()
	);

private:
	using alternative_list_type = typename Rule::alternative_list_type;

	/**
	 * @brief Whether a pivot combination should be instantiated at all.
	 *
	 * Combines what the operation admits with what this backend can
	 * execute. Named rather than spelled out where it is used, both because
	 * the two callers must agree and because MSVC fails to compile the
	 * expression when it is built inline from a generic lambda's pack.
	 *
	 * @tparam Alternative The operand_type_rule the pivots are of.
	 * @tparam Pivots The candidate pivot element types.
	 */
	template <typename Alternative, typename... Pivots>
	struct is_admissible
		: std::integral_constant<
			bool,
			type_rule_pivots_in_domain<
				typename Alternative::pivot_list_type,
				type_list<Pivots...>
			>::value &&
			Support<Pivots...>::value
		>
	{
	};

	static type_rule_interpreter get_interpreter() noexcept;

	/**
	 * @brief Dispatch the pivots of the alternative the operands follow.
	 *
	 * @tparam First The first alternative left to consider.
	 * @tparam Rest The ones after it.
	 * @param index The position of the alternative the operands follow
	 * among those left to consider.
	 */
	template <typename F, typename First, typename... Rest>
	static std::shared_ptr<program> dispatch_alternative(
		F &&factory,
		const type_rule_resolution &resolution,
		std::size_t index,
		type_list<First, Rest...> alternatives
	);

	template <typename F>
	REXLIB_NORETURN
	static std::shared_ptr<program> dispatch_alternative(
		F &&factory,
		const type_rule_resolution &resolution,
		std::size_t index,
		type_list<> alternatives
	);

	template <typename Alternative, typename F, std::size_t... PivotIndices>
	static std::shared_ptr<program> dispatch_pivots(
		F &&factory,
		const type_rule_resolution &resolution,
		std::index_sequence<PivotIndices...>
	);

	/**
	 * @brief Check the support of the pivots of the alternative the
	 * operands follow.
	 *
	 * @tparam First The first alternative left to consider.
	 * @tparam Rest The ones after it.
	 * @param index The position of the alternative the operands follow
	 * among those left to consider.
	 */
	template <typename First, typename... Rest>
	static bool check_alternative_support(
		const type_rule_resolution &resolution,
		std::size_t index,
		type_list<First, Rest...> alternatives
	);

	static bool check_alternative_support(
		const type_rule_resolution &resolution,
		std::size_t index,
		type_list<> alternatives
	);

	template <typename Alternative, std::size_t... PivotIndices>
	static bool check_support(
		const type_rule_resolution &resolution,
		std::index_sequence<PivotIndices...>
	);

	template <typename Alternative, typename F, typename Pivots>
	static std::shared_ptr<program> invoke_if(
		std::true_type supported,
		F &&factory,
		Pivots pivot_types
	);

	template <typename Alternative, typename F, typename Pivots>
	REXLIB_NORETURN
	static std::shared_ptr<program> invoke_if(
		std::false_type supported,
		F &&factory,
		Pivots pivot_types
	);
};

} // namespace rexlib

#include "rule_type_dispatch.inl"
