// SPDX-License-Identifier: GPL-3.0-only

#include "reducer_reduction_launch.hpp"

namespace rexlib
{
namespace cuda
{

template <
	typename Reducer,
	std::size_t Counters,
	typename Out,
	typename... Ins
>
inline
void launch_reducer_reduction(
	cudaStream_t stream,
	unsigned grid_size,
	const reduction_pass &pass,
	const flat_layout<sizeof...(Ins) + 1> &kept,
	const flat_layout<sizeof...(Ins) + Counters> &reduced,
	void *output,
	const std::array<const void*, sizeof...(Ins)> &inputs,
	void *scratch
)
{
	reduction_pointers<Out, sizeof...(Ins)> pointers{};
	pointers.output = static_cast<char*>(output);
	for (std::size_t i = 0; i < sizeof...(Ins); ++i)
	{
		pointers.inputs[i] = static_cast<const char*>(inputs[i]);
	}
	pointers.scratch = scratch;

	launch_reduction<Reducer, Counters, Out, Ins...>(
		stream,
		grid_size,
		pass,
		kept,
		reduced,
		pointers
	);
}

template <
	typename Reducer,
	std::size_t Counters,
	typename Out,
	typename... Ins
>
constexpr reduction_launcher<sizeof...(Ins), Counters>
get_storage_reducer_launcher() noexcept
{
	using first_input_type =
		typename type_list_element<0, type_list<Ins...>>::type;
	using accumulator_type =
		reduction_accumulator_t<Reducer, Out, first_input_type>;

	return {
		&launch_reducer_reduction<Reducer, Counters, Out, Ins...>,
		sizeof(accumulator_type),
		alignof(accumulator_type)
	};
}

template <
	typename Reducer,
	std::size_t Counters,
	typename Out,
	typename... Ins
>
constexpr reduction_launcher<sizeof...(Ins), Counters> get_reducer_launcher(
	type_list<Out> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/
) noexcept
{
	return get_storage_reducer_launcher<
		Reducer,
		Counters,
		storage_type_t<numerical_type_of<Out>::value>,
		storage_type_t<numerical_type_of<Ins>::value>...
	>();
}

template <
	typename Rule,
	typename Reducer,
	std::size_t Counters,
	typename Pivot
>
constexpr reduction_launcher<Rule::input_count, Counters>
make_reducer_launcher(std::true_type /*admitted*/) noexcept
{
	static_assert(
		Rule::output_count == 1,
		"A reduction has one output."
	);
	return get_reducer_launcher<Reducer, Counters>(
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
	std::size_t Counters,
	typename Pivot
>
constexpr reduction_launcher<Rule::input_count, Counters>
make_reducer_launcher(std::false_type /*admitted*/) noexcept
{
	return { nullptr, 0, 0 };
}

template <
	typename Rule,
	typename Reducer,
	std::size_t Counters,
	template <typename...> class Support,
	std::size_t... Types
>
constexpr reduction_launch_table<Rule::input_count, Counters>
make_reducer_launch_table(std::index_sequence<Types...> /*types*/) noexcept
{
	return {{
		make_reducer_launcher<
			Rule,
			Reducer,
			Counters,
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
				>::value &&
				Support<
					typename native_type_of<
						static_cast<numerical_type>(Types)
					>::type
				>::value
			>()
		)...
	}};
}

template <
	typename Op,
	typename Reducer,
	typename Indexing,
	template <typename...> class Support
>
const typename
	reducer_reduction_launchers<Op, Reducer, Indexing, Support>::table_type&
reducer_reduction_launchers<Op, Reducer, Indexing, Support>::get() noexcept
{
	static_assert(
		Op::type_rule_type::pivot_count == 1,
		"The type rule of the operation must have one pivot."
	);

	static constexpr table_type table = make_reducer_launch_table<
		typename Op::type_rule_type,
		Reducer,
		Indexing::count,
		Support
	>(
		std::make_index_sequence<
			static_cast<std::size_t>(numerical_type::count)
		>()
	);
	return table;
}

} // namespace cuda
} // namespace rexlib
