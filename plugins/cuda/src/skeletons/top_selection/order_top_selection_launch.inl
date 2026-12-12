// SPDX-License-Identifier: GPL-3.0-only

#include "order_top_selection_launch.hpp"

namespace rexlib
{
namespace cuda
{

template <typename Order, typename Pivot>
constexpr top_selection_launcher make_order_top_selection_launcher(
	std::true_type /*admitted*/
) noexcept
{
	using storage = storage_type_t<numerical_type_of<Pivot>::value>;
	return {
		&launch_top_selection<Order, storage>,
		&launch_top_selection_sort<Order, storage>,
		&size_top_selection_sort_storage<Order, storage>
	};
}

template <typename Order, typename Pivot>
constexpr top_selection_launcher make_order_top_selection_launcher(
	std::false_type /*admitted*/
) noexcept
{
	return { nullptr, nullptr, nullptr };
}

template <typename Rule, typename Order, std::size_t... Types>
constexpr top_selection_launch_table make_order_top_selection_launch_table(
	std::index_sequence<Types...> /*types*/
) noexcept
{
	return {{
		make_order_top_selection_launcher<
			Order,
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

template <typename Op, typename Order>
const typename order_top_selection_launchers<Op, Order>::table_type&
order_top_selection_launchers<Op, Order>::get() noexcept
{
	static_assert(
		Op::type_rule_type::pivot_count == 1,
		"The type rule of the operation must have one pivot."
	);
	static_assert(
		Op::output_operand_count == 2 && Op::input_operand_count == 1,
		"A selection has two outputs and one input."
	);

	static constexpr table_type table = make_order_top_selection_launch_table<
		typename Op::type_rule_type,
		Order
	>(
		std::make_index_sequence<
			static_cast<std::size_t>(numerical_type::count)
		>()
	);
	return table;
}

} // namespace cuda
} // namespace rexlib
