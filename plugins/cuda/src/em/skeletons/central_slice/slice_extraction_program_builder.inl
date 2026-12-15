// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extraction_program_builder.hpp"

#include "../../../dispatch/pivot_type_index.hpp"

#include <rexlib/core/numerical/numerical_type_traits.hpp>

namespace rexlib
{
namespace cuda
{

template <typename... Outs, typename... Ins>
inline
std::shared_ptr<program> slice_extraction_program_builder::make_program(
	const em::extract_slices_operation &operation,
	slice_extraction_plan &plan,
	type_list<Outs...> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/,
	command_queue &queue,
	program_cache *cache
) const
{
	using real_type =
		typename type_list_element<1, type_list<Ins...>>::type;
	return make_program(
		operation,
		plan,
		numerical_type_of<real_type>::value,
		pivot_type_index<
			em::extract_slices_operation::type_rule_type,
			type_list<Outs...>,
			type_list<Ins...>
		>::value,
		queue,
		cache
	);
}

} // namespace cuda
} // namespace rexlib
