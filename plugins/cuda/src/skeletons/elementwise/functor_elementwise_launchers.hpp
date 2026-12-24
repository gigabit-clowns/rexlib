// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "elementwise_launcher.hpp"

#include "../../loops/element_index_tags.hpp"

#include <rexlib/core/meta/type_list.hpp>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The launchers of the elementwise program that computes an operation
 * with a portable functor.
 *
 * Declared here for the builder, which a host source compiles. Defined in
 * `functor_elementwise_launch.hpp`, which only a CUDA source includes: the
 * launch table source of the program instantiates this type explicitly, and
 * that is the one definition its builder links to.
 *
 * @tparam Op The operation. Its type rule has one pivot, or alternatives of
 * one pivot each.
 * @tparam Functor The portable functor of the operation: invoked with the
 * value of each input, and then with each index of @p Indexing as a
 * `std::size_t`, it returns the value of the output, or a pair or a tuple
 * with the value of each output. Default constructible.
 * @tparam Indexing The indices the functor is invoked with after the values:
 * none for @ref no_index_tag, and the index of the element within the core
 * of the outputs for @ref core_index_tag.
 */
template <typename Op, typename Functor, typename Indexing = no_index_tag>
struct functor_elementwise_launchers
{
	using indexing_type = Indexing;
	using table_type = elementwise_launch_table<
		Op::output_operand_count,
		Op::input_operand_count,
		Indexing::count,
		type_list_size<
			typename Op::type_rule_type::alternative_list_type
		>::value
	>;

	/**
	 * @brief Get the launchers.
	 *
	 * @return const table_type& One launcher for each element type the type
	 * rule of @p Op admits for its pivot, or for that of each alternative.
	 */
	static const table_type& get() noexcept;
};

} // namespace cuda
} // namespace rexlib
