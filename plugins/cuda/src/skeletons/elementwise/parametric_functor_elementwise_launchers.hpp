// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "elementwise_launcher_binder.hpp"

#include "../../loops/element_index_tags.hpp"

#include <tuple>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The launchers of the elementwise program that computes an operation
 * with a portable functor that holds parameters of the operation.
 *
 * Each is a binder: handed the arguments of the functor, it constructs the
 * functor in the type the kernel computes in and returns the launcher that
 * carries it. An argument that is a `scalar_value` is a value of the element
 * type, converted to the type the functor computes in; any other is handed
 * over as it is.
 *
 * Declared here for the builder, which a host source compiles. Defined in
 * `parametric_functor_elementwise_launch.hpp`, which only a CUDA source
 * includes: the launch table source of the program instantiates this type
 * explicitly, and that is the one definition its builder links to.
 *
 * @tparam Op The operation. Its type rule has one pivot.
 * @tparam Functor The portable functor of the operation, a template over
 * the type it computes in, which is the one a kernel computes the pivot's
 * elements in. Constructed from the arguments, in their order, and then
 * invoked as the functor of @ref functor_elementwise_launchers is.
 * @tparam Indexing The indices the functor is invoked with after the values:
 * none for @ref no_index_tag, and the index of the element within the core
 * of the outputs for @ref core_index_tag.
 * @tparam Arguments The type of each argument the functor is constructed
 * from.
 */
template <
	typename Op,
	template <typename> class Functor,
	typename Indexing,
	typename... Arguments
>
struct parametric_functor_elementwise_launchers
{
	using indexing_type = Indexing;
	using arguments_type = std::tuple<Arguments...>;
	using table_type = elementwise_binder_table<
		arguments_type,
		Op::output_operand_count,
		Op::input_operand_count,
		Indexing::count
	>;

	/**
	 * @brief Get the binders.
	 *
	 * @return const table_type& One binder for each element type the type
	 * rule of @p Op admits for its pivot.
	 */
	static const table_type& get() noexcept;
};

} // namespace cuda
} // namespace rexlib
