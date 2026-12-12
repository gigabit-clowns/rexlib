// SPDX-License-Identifier: GPL-3.0-only

#include "reducer_map_launch.hpp"

namespace rexlib
{
namespace cuda
{

template <
	typename Reducer,
	typename MapFunctor,
	typename... Outs,
	typename... Ins
>
constexpr reduce_map_launcher<sizeof...(Outs), sizeof...(Ins)>
get_reducer_map_launcher(
	type_list<Outs...> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/
) noexcept
{
	using first_input_type = storage_type_t<
		numerical_type_of<
			typename type_list_element<0, type_list<Ins...>>::type
		>::value
	>;
	using statistics_type = reduced_statistics_t<Reducer, first_input_type>;
	static_assert(
		std::is_same<
			reduction_accumulator_t<Reducer, statistics_type, first_input_type>,
			reduction_accumulator_t<Reducer, first_input_type, first_input_type>
		>::value,
		"A reducer of statistics computes its accumulator from the type of "
		"the input alone."
	);
	static_assert(
		std::is_trivially_copyable<statistics_type>::value,
		"The statistics are kept in a buffer of the device, so they are "
		"trivially copyable."
	);

	return {
		get_storage_reducer_launcher<
			Reducer,
			0,
			statistics_type,
			storage_type_t<numerical_type_of<Ins>::value>...
		>(),
		&launch_functor_elementwise<
			MapFunctor,
			type_list<storage_type_t<numerical_type_of<Outs>::value>...>,
			type_list<
				storage_type_t<numerical_type_of<Ins>::value>...,
				statistics_type
			>,
			0
		>,
		sizeof(statistics_type),
		alignof(statistics_type)
	};
}

template <
	typename Rule,
	typename Reducer,
	typename MapFunctor,
	typename Pivot
>
constexpr reduce_map_launcher<Rule::output_count, Rule::input_count>
make_reducer_map_launcher(std::true_type /*admitted*/) noexcept
{
	return get_reducer_map_launcher<Reducer, MapFunctor>(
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

template <
	typename Rule,
	typename Reducer,
	typename MapFunctor,
	typename Pivot
>
constexpr reduce_map_launcher<Rule::output_count, Rule::input_count>
make_reducer_map_launcher(std::false_type /*admitted*/) noexcept
{
	return { { nullptr, 0, 0 }, nullptr, 0, 0 };
}

template <
	typename Rule,
	typename Reducer,
	typename MapFunctor,
	std::size_t... Types
>
constexpr reduce_map_launch_table<Rule::output_count, Rule::input_count>
make_reducer_map_launch_table(std::index_sequence<Types...> /*types*/) noexcept
{
	return {{
		make_reducer_map_launcher<
			Rule,
			Reducer,
			MapFunctor,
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

template <typename Op, typename Reducer, typename MapFunctor>
const typename reducer_map_launchers<Op, Reducer, MapFunctor>::table_type&
reducer_map_launchers<Op, Reducer, MapFunctor>::get() noexcept
{
	static_assert(
		Op::type_rule_type::pivot_count == 1,
		"The type rule of the operation must have one pivot."
	);

	static constexpr table_type table = make_reducer_map_launch_table<
		typename Op::type_rule_type,
		Reducer,
		MapFunctor
	>(
		std::make_index_sequence<
			static_cast<std::size_t>(numerical_type::count)
		>()
	);
	return table;
}

} // namespace cuda
} // namespace rexlib
