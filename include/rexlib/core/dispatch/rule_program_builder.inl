// SPDX-License-Identifier: GPL-3.0-only

#include "rule_program_builder.hpp"

#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/operation/operation_cast.hpp>
#include <rexlib/core/operation/type_rule/operation_data_types.hpp>
#include <rexlib/core/platform/constexpr.hpp>

#include <stdexcept>
#include <string>

namespace rexlib
{

template <
	typename Derived,
	typename Base,
	typename Op,
	template <typename...> class Support
>
inline
operation_id
rule_program_builder<Derived, Base, Op, Support>
::get_operation_id() const noexcept
{
	return operation_id::of<Op>();
}

template <
	typename Derived,
	typename Base,
	typename Op,
	template <typename...> class Support
>
inline
backend_priority
rule_program_builder<Derived, Base, Op, Support>::get_suitability(
	const operation &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	command_queue &queue
) const
{
	REXLIB_CONST_CONSTEXPR auto output_count = Op::output_operand_count;
	REXLIB_CONST_CONSTEXPR auto input_count = Op::input_operand_count;
	using shape_rule_type = typename Op::shape_rule_type;

	const auto base = Base::get_suitability(
		operation,
		output_descriptors,
		input_descriptors,
		queue
	);
	if (base == backend_priority::unsupported)
	{
		return base;
	}

	if (
		output_descriptors.size() != output_count ||
		input_descriptors.size() != input_count
	)
	{
		return backend_priority::unsupported;
	}

	const auto reaches_cores =
		reaches_core_ranks(
			output_descriptors,
			get_core_ranks(
				typename shape_rule_type::output_core_list_type()
			)
		) &&
		reaches_core_ranks(
			input_descriptors,
			get_core_ranks(typename shape_rule_type::input_core_list_type())
		);
	if (!reaches_cores)
	{
		return backend_priority::unsupported;
	}

	std::array<numerical_type, output_count> output_types{};
	std::array<numerical_type, input_count> input_types{};
	extract_data_types(output_types, output_descriptors);
	extract_data_types(input_types, input_descriptors);
	const auto operation_data_types =
		get_operation_data_types(operation_cast<Op>(operation));

	const auto supported = type_dispatch_type::is_supported(
		make_span(output_types.data(), output_count),
		make_span(input_types.data(), input_count),
		make_span(operation_data_types.data(), operation_data_types.size())
	);
	if (!supported)
	{
		return backend_priority::unsupported;
	}

	return base;
}

template <
	typename Derived,
	typename Base,
	typename Op,
	template <typename...> class Support
>
inline
std::shared_ptr<program>
rule_program_builder<Derived, Base, Op, Support>::build(
	const operation &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	command_queue &queue,
	program_cache *cache
) const
{
	REXLIB_CONST_CONSTEXPR auto output_count = Op::output_operand_count;
	REXLIB_CONST_CONSTEXPR auto input_count = Op::input_operand_count;

	const auto &typed_operation = operation_cast<Op>(operation);

	if (output_descriptors.size() != output_count)
	{
		throw std::invalid_argument(
			std::string(Op::get_static_descriptor().get_name()) +
			": Unexpected output descriptor count."
		);
	}
	if (input_descriptors.size() != input_count)
	{
		throw std::invalid_argument(
			std::string(Op::get_static_descriptor().get_name()) +
			": Unexpected input descriptor count."
		);
	}

	std::array<numerical_type, output_count> output_types{};
	std::array<numerical_type, input_count> input_types{};
	extract_data_types(output_types, output_descriptors);
	extract_data_types(input_types, input_descriptors);
	const auto operation_data_types =
		get_operation_data_types(typed_operation);

	const Derived &derived = get_derived();
	auto plan = derived.make_plan(
		typed_operation,
		output_descriptors,
		input_descriptors
	);

	return type_dispatch_type::dispatch(
		Op::get_static_descriptor(),
		[&derived, &typed_operation, &plan, &queue, cache]
		(auto output_element_types, auto input_element_types)
		{
			return derived.make_program(
				typed_operation,
				plan,
				output_element_types,
				input_element_types,
				queue,
				cache
			);
		},
		output_types,
		input_types,
		make_span(operation_data_types.data(), operation_data_types.size())
	);
}

template <
	typename Derived,
	typename Base,
	typename Op,
	template <typename...> class Support
>
inline
const Derived&
rule_program_builder<Derived, Base, Op, Support>
::get_derived() const noexcept
{
	return static_cast<const Derived&>(*this);
}

template <
	typename Derived,
	typename Base,
	typename Op,
	template <typename...> class Support
>
template <typename... Cores>
inline
std::array<std::size_t, sizeof...(Cores)>
rule_program_builder<Derived, Base, Op, Support>::get_core_ranks(
	type_list<Cores...> /*cores*/
) noexcept
{
	return {{ Cores::axis_count... }};
}

template <
	typename Derived,
	typename Base,
	typename Op,
	template <typename...> class Support
>
template <std::size_t Count>
inline
bool rule_program_builder<Derived, Base, Op, Support>::reaches_core_ranks(
	span<const operand_descriptor> descriptors,
	const std::array<std::size_t, Count> &core_ranks
) noexcept
{
	for (std::size_t i = 0; i < Count; ++i)
	{
		if (descriptors[i].get_layout().get_rank() < core_ranks[i])
		{
			return false;
		}
	}

	return true;
}

template <
	typename Derived,
	typename Base,
	typename Op,
	template <typename...> class Support
>
template <std::size_t Count>
inline
void rule_program_builder<Derived, Base, Op, Support>::extract_data_types(
	std::array<numerical_type, Count> &types,
	span<const operand_descriptor> descriptors
) noexcept
{
	for (std::size_t i = 0; i < Count; ++i)
	{
		types[i] = descriptors[i].get_data_type();
	}
}

} // namespace rexlib
