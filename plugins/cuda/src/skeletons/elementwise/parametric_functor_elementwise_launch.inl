// SPDX-License-Identifier: GPL-3.0-only

#include "parametric_functor_elementwise_launch.hpp"

namespace rexlib
{
namespace cuda
{

template <
	typename Functor,
	typename Compute,
	typename... Arguments,
	std::size_t... ArgumentIndices
>
inline
Functor make_parametric_functor(
	const std::tuple<Arguments...> &arguments,
	std::index_sequence<ArgumentIndices...> /*argument_indices*/
)
{
	return Functor(
		make_functor_argument<Compute>(
			std::get<ArgumentIndices>(arguments)
		)...
	);
}

template <
	template <typename> class Functor,
	typename Compute,
	typename Outputs,
	typename Inputs,
	std::size_t Indices,
	typename Arguments
>
inline
bound_elementwise_launcher<
	type_list_size<Outputs>::value,
	type_list_size<Inputs>::value,
	Indices
>
bind_functor_elementwise(const Arguments &arguments)
{
	using functor_type = Functor<Compute>;

	const auto functor = make_parametric_functor<functor_type, Compute>(
		arguments,
		std::make_index_sequence<std::tuple_size<Arguments>::value>()
	);

	return [functor] (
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
			functor_element<functor_type, Outputs, Inputs, Indices>(
				outputs,
				inputs,
				functor
			)
		);
	};
}

template <
	template <typename> class Functor,
	std::size_t Indices,
	typename Arguments,
	typename Pivot,
	typename... Outs,
	typename... Ins
>
constexpr elementwise_launcher_binder<
	Arguments,
	sizeof...(Outs),
	sizeof...(Ins),
	Indices
>
get_functor_binder(
	type_list<Outs...> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/
) noexcept
{
	return &bind_functor_elementwise<
		Functor,
		compute_type_t<storage_type_t<numerical_type_of<Pivot>::value>>,
		type_list<storage_type_t<numerical_type_of<Outs>::value>...>,
		type_list<storage_type_t<numerical_type_of<Ins>::value>...>,
		Indices,
		Arguments
	>;
}

template <
	typename Rule,
	template <typename> class Functor,
	std::size_t Indices,
	typename Arguments,
	typename Pivot
>
constexpr elementwise_launcher_binder<
	Arguments,
	Rule::output_count,
	Rule::input_count,
	Indices
>
make_functor_binder(std::true_type /*admitted*/) noexcept
{
	return get_functor_binder<Functor, Indices, Arguments, Pivot>(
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
	template <typename> class Functor,
	std::size_t Indices,
	typename Arguments,
	typename Pivot
>
constexpr elementwise_launcher_binder<
	Arguments,
	Rule::output_count,
	Rule::input_count,
	Indices
>
make_functor_binder(std::false_type /*admitted*/) noexcept
{
	return nullptr;
}

template <
	typename Rule,
	template <typename> class Functor,
	std::size_t Indices,
	typename Arguments,
	std::size_t... Types
>
constexpr elementwise_binder_table<
	Arguments,
	Rule::output_count,
	Rule::input_count,
	Indices
>
make_functor_binder_table(std::index_sequence<Types...> /*types*/) noexcept
{
	return {{
		make_functor_binder<
			Rule,
			Functor,
			Indices,
			Arguments,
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

template <
	typename Op,
	template <typename> class Functor,
	typename Indexing,
	typename... Arguments
>
const typename parametric_functor_elementwise_launchers<
	Op,
	Functor,
	Indexing,
	Arguments...
>::table_type&
parametric_functor_elementwise_launchers<
	Op,
	Functor,
	Indexing,
	Arguments...
>::get() noexcept
{
	static_assert(
		Op::type_rule_type::pivot_count == 1,
		"The type rule of the operation must have one pivot."
	);

	static constexpr table_type table =
		make_functor_binder_table<
			typename Op::type_rule_type,
			Functor,
			Indexing::count,
			arguments_type
		>(
			std::make_index_sequence<
				static_cast<std::size_t>(numerical_type::count)
			>()
		);

	return table;
}

} // namespace cuda
} // namespace rexlib
