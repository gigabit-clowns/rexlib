// SPDX-License-Identifier: GPL-3.0-only

#include "sample_copy_program_builder.hpp"

namespace sample
{

template <typename Out, typename In>
inline
std::shared_ptr<rexlib::program> sample_copy_program_builder::make_program(
	const rexlib::ops::copy_operation & /*operation*/,
	sample_copy_plan &plan,
	rexlib::type_list<Out> /*output_element_types*/,
	rexlib::type_list<In> /*input_element_types*/,
	rexlib::command_queue & /*queue*/,
	rexlib::program_cache *cache
) const
{
	return make_copy_program(plan, cache);
}

} // namespace sample
