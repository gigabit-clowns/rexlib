// SPDX-License-Identifier: GPL-3.0-only

#include "rule_type_dispatch.hpp"

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type_dispatch.hpp>
#include <rexlib/core/operation/type_rule/type_rule_descriptor_table.hpp>

#include <stdexcept>

namespace rexlib
{

template <typename Rule, template <typename...> class Support>
type_rule_interpreter
rule_type_dispatch<Rule, Support>::get_interpreter() noexcept
{
	return type_rule_interpreter(
		type_rule_descriptor_table<alternative_list_type>::get()
	);
}

template <typename Rule, template <typename...> class Support>
template <typename First, typename... Rest>
bool rule_type_dispatch<Rule, Support>::check_alternative_support(
	const type_rule_resolution &resolution,
	std::size_t index,
	type_list<First, Rest...> /*alternatives*/
)
{
	if (index != 0)
	{
		return check_alternative_support(
			resolution,
			index - 1,
			type_list<Rest...>()
		);
	}

	return check_support<First>(
		resolution,
		std::make_index_sequence<First::pivot_count>()
	);
}

template <typename Rule, template <typename...> class Support>
bool rule_type_dispatch<Rule, Support>::check_alternative_support(
	const type_rule_resolution& /*resolution*/,
	std::size_t /*index*/,
	type_list<> /*alternatives*/
)
{
	return false;
}

template <typename Rule, template <typename...> class Support>
template <typename Alternative, std::size_t... PivotIndices>
bool rule_type_dispatch<Rule, Support>::check_support(
	const type_rule_resolution &resolution,
	std::index_sequence<PivotIndices...>
)
{
	// Only the predicate is instantiated here, never the factory, so
	// asking is cheap even for a rule with several pivots.
	return dispatch_numerical_types(
		[] (auto... tags) -> bool
		{
			return is_admissible<
				Alternative,
				typename decltype(tags)::type...
			>::value;
		},
		resolution.get_pivot(PivotIndices)...
	);
}

template <typename Rule, template <typename...> class Support>
bool rule_type_dispatch<Rule, Support>::is_supported(
	span<const numerical_type> output_types,
	span<const numerical_type> input_types,
	span<const numerical_type> operation_data_types
) noexcept
{
	const auto resolution = get_interpreter().resolve(
		operation_data_types,
		output_types,
		input_types
	);
	if (!resolution)
	{
		return false;
	}

	try
	{
		return check_alternative_support(
			resolution,
			resolution.get_alternative(),
			alternative_list_type()
		);
	}
	catch (...)
	{
		// Being asked whether a configuration is supported is never an
		// error, so anything unexpected answers no rather than escaping.
		return false;
	}
}

template <typename Rule, template <typename...> class Support>
template <typename Alternative, typename F, typename Pivots>
std::shared_ptr<program>
rule_type_dispatch<Rule, Support>::invoke_if(
	std::true_type /*supported*/,
	F &&factory,
	Pivots /*pivot_types*/
)
{
	return std::forward<F>(factory)(
		type_rule_operand_types_t<
			typename Alternative::output_slot_list_type,
			Pivots
		>(),
		type_rule_operand_types_t<
			typename Alternative::input_slot_list_type,
			Pivots
		>()
	);
}

template <typename Rule, template <typename...> class Support>
template <typename Alternative, typename F, typename Pivots>
std::shared_ptr<program>
rule_type_dispatch<Rule, Support>::invoke_if(
	std::false_type /*supported*/,
	F&& /*factory*/,
	Pivots /*pivot_types*/
)
{
	throw std::invalid_argument(
		"rule_type_dispatch: this backend does not support the requested "
		"element type."
	);
}

template <typename Rule, template <typename...> class Support>
template <typename F, typename First, typename... Rest>
std::shared_ptr<program>
rule_type_dispatch<Rule, Support>::dispatch_alternative(
	F &&factory,
	const type_rule_resolution &resolution,
	std::size_t index,
	type_list<First, Rest...> /*alternatives*/
)
{
	if (index != 0)
	{
		return dispatch_alternative(
			std::forward<F>(factory),
			resolution,
			index - 1,
			type_list<Rest...>()
		);
	}

	return dispatch_pivots<First>(
		std::forward<F>(factory),
		resolution,
		std::make_index_sequence<First::pivot_count>()
	);
}

template <typename Rule, template <typename...> class Support>
template <typename F>
std::shared_ptr<program>
rule_type_dispatch<Rule, Support>::dispatch_alternative(
	F&& /*factory*/,
	const type_rule_resolution& /*resolution*/,
	std::size_t /*index*/,
	type_list<> /*alternatives*/
)
{
	throw std::invalid_argument(
		"rule_type_dispatch: the rule has no such alternative."
	);
}

template <typename Rule, template <typename...> class Support>
template <typename Alternative, typename F, std::size_t... PivotIndices>
std::shared_ptr<program>
rule_type_dispatch<Rule, Support>::dispatch_pivots(
	F &&factory,
	const type_rule_resolution &resolution,
	std::index_sequence<PivotIndices...>
)
{
	return dispatch_numerical_types(
		[&factory] (auto... tags) -> std::shared_ptr<program>
		{
			using pivot_types = type_list<typename decltype(tags)::type...>;

			// The operation's own domain gates instantiation, so a kernel
			// never has to compile for an element type the operation
			// does not accept.
			using admissible = typename is_admissible<
				Alternative,
				typename decltype(tags)::type...
			>::type;

			return invoke_if<Alternative>(
				admissible(),
				std::forward<F>(factory),
				pivot_types()
			);
		},
		resolution.get_pivot(PivotIndices)...
	);
}

template <typename Rule, template <typename...> class Support>
template <typename F, std::size_t OutputCount, std::size_t InputCount>
std::shared_ptr<program>
rule_type_dispatch<Rule, Support>::dispatch(
	const operation_descriptor &descriptor,
	F &&factory,
	const std::array<numerical_type, OutputCount> &output_types,
	const std::array<numerical_type, InputCount> &input_types,
	span<const numerical_type> operation_data_types
)
{
	static_assert(
		OutputCount == Rule::output_count,
		"The operand arrays do not match the output arity of the rule."
	);
	static_assert(
		InputCount == Rule::input_count,
		"The operand arrays do not match the input arity of the rule."
	);

	const auto interpreter = get_interpreter();
	const auto resolution = interpreter.resolve(
		operation_data_types,
		make_span(output_types.data(), OutputCount),
		make_span(input_types.data(), InputCount)
	);
	if (!resolution)
	{
		interpreter.throw_error(descriptor, resolution);
	}

	return dispatch_alternative(
		std::forward<F>(factory),
		resolution,
		resolution.get_alternative(),
		alternative_list_type()
	);
}

} // namespace rexlib
