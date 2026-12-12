// SPDX-License-Identifier: GPL-3.0-only

#include "reducer_scan_launch.hpp"

namespace rexlib
{
namespace cuda
{

template <typename Reducer, typename Out, typename In>
constexpr scan_launcher get_reducer_scan_launcher(
	type_list<Out> output_element_types,
	type_list<In> input_element_types
) noexcept
{
	return {
		get_reducer_launcher<Reducer, 0>(
			output_element_types,
			input_element_types
		),
		&launch_reducer_scan<
			Reducer,
			storage_type_t<numerical_type_of<Out>::value>,
			storage_type_t<numerical_type_of<In>::value>
		>
	};
}

template <typename Rule, typename Reducer, typename Pivot>
constexpr scan_launcher make_reducer_scan_launcher(
	std::true_type /*admitted*/
) noexcept
{
	static_assert(
		Rule::output_count == 1 && Rule::input_count == 1,
		"A scan has one output and one input."
	);
	return get_reducer_scan_launcher<Reducer>(
		type_rule_operand_types_t<
			typename Rule::output_slot_list_type,
			type_list<Pivot>
		>(),
		type_rule_operand_types_t<
			typename Rule::input_slot_list_type,
			type_list<Pivot>
		>()
	);
}

template <typename Rule, typename Reducer, typename Pivot>
constexpr scan_launcher make_reducer_scan_launcher(
	std::false_type /*admitted*/
) noexcept
{
	return { { nullptr, 0, 0 }, nullptr };
}

template <typename Rule, typename Reducer, std::size_t... Types>
constexpr scan_launch_table make_reducer_scan_launch_table(
	std::index_sequence<Types...> /*types*/
) noexcept
{
	return {{
		make_reducer_scan_launcher<
			Rule,
			Reducer,
			typename native_type_of<static_cast<numerical_type>(Types)>::type
		>(
			std::integral_constant<
				bool,
				type_rule_pivots_in_domain<
					typename Rule::pivot_list_type,
					type_list<
						typename native_type_of<
							static_cast<numerical_type>(Types)
						>::type
					>
				>::value
			>()
		)...
	}};
}

template <typename Op, typename Reducer>
const typename reducer_scan_launchers<Op, Reducer>::table_type&
reducer_scan_launchers<Op, Reducer>::get() noexcept
{
	static_assert(
		Op::type_rule_type::pivot_count == 1,
		"The type rule of the operation must have one pivot."
	);

	static constexpr table_type table = make_reducer_scan_launch_table<
		typename Op::type_rule_type,
		Reducer
	>(
		std::make_index_sequence<
			static_cast<std::size_t>(numerical_type::count)
		>()
	);
	return table;
}

} // namespace cuda
} // namespace rexlib
