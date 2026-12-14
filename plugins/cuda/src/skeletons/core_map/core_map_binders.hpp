// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "core_map_launcher.hpp"

#include "../../loops/core_map_launch.hpp"
#include "../../numerical/element_types.hpp"

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/type_rule/type_rule_pivots_in_domain.hpp>

#include <array>
#include <cstddef>
#include <type_traits>
#include <utility>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Make the launcher of a core map over elements stored as a type.
 *
 * @tparam CoreMap The core map, a template over the type its elements are
 * stored as. Constructed on the host, at every launch, from the arguments,
 * the start of the buffer of every output and every input and their cores,
 * in that order; then run as @ref launch_core_map takes it.
 * @tparam Storage The type the elements of the pivot are stored as.
 * @tparam Arguments The arguments, a `std::tuple`.
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 * @param arguments The arguments, which the launcher holds.
 * @return bound_core_map_launcher<Outputs, Inputs> The launcher.
 */
template <
	template <typename> class CoreMap,
	typename Storage,
	typename Arguments,
	std::size_t Outputs,
	std::size_t Inputs
>
bound_core_map_launcher<Outputs, Inputs> bind_core_map(
	const Arguments &arguments
)
{
	return [arguments] (
		cudaStream_t stream,
		const launch_geometry &geometry,
		const flat_layout<Outputs + Inputs> &layout,
		const core_walk &walk,
		const core_map_schedule &schedule,
		const std::array<void*, Outputs> &outputs,
		const std::array<const void*, Inputs> &inputs,
		const std::array<device_core, Outputs> &output_cores,
		const std::array<device_core, Inputs> &input_cores
	)
	{
		launch_core_map(
			stream,
			geometry,
			layout,
			walk,
			schedule,
			CoreMap<Storage>(
				arguments,
				outputs,
				inputs,
				output_cores,
				input_cores
			)
		);
	};
}

/**
 * @brief Get the binder of a core map for one element type of the pivot,
 * null where the type rule does not admit it.
 */
template <
	typename Rule,
	template <typename> class CoreMap,
	typename Arguments,
	std::size_t Type
>
constexpr core_map_launcher_binder<
	Arguments,
	Rule::output_count,
	Rule::input_count
>
make_core_map_binder(std::true_type /*admitted*/) noexcept
{
	return &bind_core_map<
		CoreMap,
		storage_type_t<static_cast<numerical_type>(Type)>,
		Arguments,
		Rule::output_count,
		Rule::input_count
	>;
}

template <
	typename Rule,
	template <typename> class CoreMap,
	typename Arguments,
	std::size_t Type
>
constexpr core_map_launcher_binder<
	Arguments,
	Rule::output_count,
	Rule::input_count
>
make_core_map_binder(std::false_type /*admitted*/) noexcept
{
	return nullptr;
}

template <
	typename Rule,
	template <typename> class CoreMap,
	typename Arguments,
	std::size_t... Types
>
constexpr core_map_binder_table<
	Arguments,
	Rule::output_count,
	Rule::input_count
>
make_core_map_binder_table(std::index_sequence<Types...> /*types*/) noexcept
{
	return {{
		make_core_map_binder<Rule, CoreMap, Arguments, Types>(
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

/**
 * @brief Make the binders of a core map program, one for every element
 * type the type rule of its operation admits for its pivot.
 *
 * @tparam Rule The type rule of the operation. It has one pivot.
 * @tparam CoreMap The core map, as @ref bind_core_map takes it.
 * @tparam Arguments The arguments the binders take, a `std::tuple`.
 * @return core_map_binder_table The binders, in the order of
 * numerical_type, null where the rule does not admit the type.
 */
template <
	typename Rule,
	template <typename> class CoreMap,
	typename Arguments
>
constexpr core_map_binder_table<
	Arguments,
	Rule::output_count,
	Rule::input_count
>
make_core_map_binder_table() noexcept
{
	static_assert(
		Rule::pivot_count == 1,
		"The type rule of a core map must have one pivot."
	);
	return make_core_map_binder_table<Rule, CoreMap, Arguments>(
		std::make_index_sequence<
			static_cast<std::size_t>(numerical_type::count)
		>()
	);
}

} // namespace cuda
} // namespace rexlib
