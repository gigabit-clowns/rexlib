// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "functor_element.hpp"
#include "parametric_functor_elementwise_launchers.hpp"

#include "../../loops/elementwise_launch.hpp"
#include "../../numerical/element_types.hpp"
#include "../../numerical/functor_argument.hpp"

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/type_rule/type_rule_operand_types.hpp>
#include <rexlib/core/operation/type_rule/type_rule_pivots_in_domain.hpp>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Construct a portable functor from the arguments of its operation.
 *
 * @tparam Functor The functor.
 * @tparam Compute The type the functor computes in.
 * @tparam Arguments The type of each argument.
 * @tparam ArgumentIndices The index of every argument.
 * @param arguments The arguments, in the order the functor is constructed
 * from them.
 * @return Functor The functor, constructed from each argument as
 * @ref make_functor_argument gives it.
 * @throws std::bad_cast If an argument is a scalar that does not convert to
 * @p Compute.
 */
template <
	typename Functor,
	typename Compute,
	typename... Arguments,
	std::size_t... ArgumentIndices
>
Functor make_parametric_functor(
	const std::tuple<Arguments...> &arguments,
	std::index_sequence<ArgumentIndices...> argument_indices
);

/**
 * @brief Make the launcher of a portable functor that holds parameters of
 * its operation, over the elements of operands of given storage types.
 *
 * An @ref elementwise_launcher_binder.
 *
 * @tparam Functor The functor, a template over the type it computes in.
 * @tparam Compute The type the functor computes in.
 * @tparam Outputs type_list of the storage type of each output.
 * @tparam Inputs type_list of the storage type of each input.
 * @tparam Indices Number of indices the functor is invoked with.
 * @tparam Arguments The arguments the functor is constructed from, a
 * `std::tuple`.
 */
template <
	template <typename> class Functor,
	typename Compute,
	typename Outputs,
	typename Inputs,
	std::size_t Indices,
	typename Arguments
>
bound_elementwise_launcher<
	type_list_size<Outputs>::value,
	type_list_size<Inputs>::value,
	Indices
>
bind_functor_elementwise(const Arguments &arguments);

/**
 * @brief Get the binder of a portable functor that holds parameters of its
 * operation, over operands of given element types.
 *
 * @tparam Functor The functor, a template over the type it computes in.
 * @tparam Indices Number of indices the functor is invoked with.
 * @tparam Arguments The arguments the functor is constructed from, a
 * `std::tuple`.
 * @tparam Pivot The element type of the pivot, whose compute type the
 * functor computes in.
 * @tparam Outs The element type of each output.
 * @tparam Ins The element type of each input.
 * @return elementwise_launcher_binder The binder over their storage types.
 */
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
	type_list<Outs...> output_element_types,
	type_list<Ins...> input_element_types
) noexcept;

/**
 * @brief Make the binder of a portable functor for an element type of the
 * pivot that a type rule admits.
 *
 * @tparam Rule The type rule. It has one pivot.
 * @tparam Functor The functor, a template over the type it computes in.
 * @tparam Indices Number of indices the functor is invoked with.
 * @tparam Arguments The arguments the functor is constructed from, a
 * `std::tuple`.
 * @tparam Pivot The element type of the pivot.
 * @return elementwise_launcher_binder The binder over the operand types the
 * rule gives for @p Pivot.
 */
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
make_functor_binder(std::true_type admitted) noexcept;

/**
 * @brief Make no binder, for an element type of the pivot that a type rule
 * does not admit.
 *
 * @return elementwise_launcher_binder Null.
 */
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
make_functor_binder(std::false_type admitted) noexcept;

/**
 * @brief Make the binders of a portable functor for a type rule.
 *
 * @tparam Rule The type rule. It has one pivot.
 * @tparam Functor The functor, a template over the type it computes in.
 * @tparam Indices Number of indices the functor is invoked with.
 * @tparam Arguments The arguments the functor is constructed from, a
 * `std::tuple`.
 * @tparam Types The index of every element type, in the order of
 * numerical_type.
 * @return elementwise_binder_table One binder for each element type the
 * rule admits for its pivot, null for the others.
 */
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
make_functor_binder_table(std::index_sequence<Types...> types) noexcept;

} // namespace cuda
} // namespace rexlib

#include "parametric_functor_elementwise_launch.inl"
