// SPDX-License-Identifier: GPL-3.0-only

#include "functor_elementwise_launch.hpp"

namespace rexlib
{
namespace cuda
{

template <
	typename Functor,
	typename Outputs,
	typename Inputs,
	std::size_t Indices
>
inline
void launch_functor_elementwise(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<
		type_list_size<Outputs>::value + type_list_size<Inputs>::value +
		Indices
	> &layout,
	const std::array<void*, type_list_size<Outputs>::value> &outputs,
	const std::array<const void*, type_list_size<Inputs>::value> &inputs
)
{
	launch_elementwise(
		stream,
		geometry,
		layout,
		functor_element<Functor, Outputs, Inputs, Indices>(outputs, inputs)
	);
}

template <
	typename Functor,
	std::size_t Indices,
	typename... Outs,
	typename... Ins
>
constexpr elementwise_launcher<sizeof...(Outs), sizeof...(Ins), Indices>
get_functor_launcher(
	type_list<Outs...> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/
) noexcept
{
	return &launch_functor_elementwise<
		Functor,
		type_list<storage_type_t<numerical_type_of<Outs>::value>...>,
		type_list<storage_type_t<numerical_type_of<Ins>::value>...>,
		Indices
	>;
}

template <typename Rule, typename Functor, std::size_t Indices, typename Pivot>
constexpr elementwise_launcher<Rule::output_count, Rule::input_count, Indices>
make_functor_launcher(std::true_type /*admitted*/) noexcept
{
	return get_functor_launcher<Functor, Indices>(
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

template <typename Rule, typename Functor, std::size_t Indices, typename Pivot>
constexpr elementwise_launcher<Rule::output_count, Rule::input_count, Indices>
make_functor_launcher(std::false_type /*admitted*/) noexcept
{
	return nullptr;
}

template <
	typename Rule,
	typename Functor,
	std::size_t Indices,
	std::size_t Entry
>
constexpr elementwise_launcher<Rule::output_count, Rule::input_count, Indices>
make_functor_launch_table_entry() noexcept
{
	constexpr auto type_count = static_cast<std::size_t>(numerical_type::count);
	using alternative_type = typename type_list_element<
		Entry / type_count,
		typename Rule::alternative_list_type
	>::type;
	using pivot_type = typename native_type_of<
		static_cast<numerical_type>(Entry % type_count)
	>::type;

	static_assert(
		alternative_type::pivot_count == 1,
		"The type rule of the operation must have one pivot."
	);

	return make_functor_launcher<
		alternative_type,
		Functor,
		Indices,
		pivot_type
	>(
		std::integral_constant<
			bool,
			type_rule_pivots_in_domain<
				typename alternative_type::pivot_list_type,
				type_list<pivot_type>
			>::value
		>()
	);
}

template <
	typename Rule,
	typename Functor,
	std::size_t Indices,
	std::size_t... Entries
>
constexpr elementwise_launch_table<
	Rule::output_count,
	Rule::input_count,
	Indices,
	type_list_size<typename Rule::alternative_list_type>::value
>
make_functor_launch_table(std::index_sequence<Entries...> /*entries*/) noexcept
{
	return {{
		make_functor_launch_table_entry<Rule, Functor, Indices, Entries>()...
	}};
}

template <typename Op, typename Functor, typename Indexing>
const typename functor_elementwise_launchers<Op, Functor, Indexing>
::table_type&
functor_elementwise_launchers<Op, Functor, Indexing>::get() noexcept
{
	static constexpr table_type table =
		make_functor_launch_table<
			typename Op::type_rule_type,
			Functor,
			Indexing::count
		>(
			std::make_index_sequence<std::tuple_size<table_type>::value>()
		);

	return table;
}

} // namespace cuda
} // namespace rexlib
