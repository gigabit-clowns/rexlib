// SPDX-License-Identifier: GPL-3.0-only

#include "sample_arange_program_builder.hpp"

#include "sample_arange_program.hpp"

#include <rexlib/core/numerical/scalar_value.hpp>

#include <cstddef>
#include <vector>

namespace sample
{

template <typename Out>
inline
std::shared_ptr<rexlib::program> sample_arange_program_builder::make_program(
	const rexlib::ops::arange_operation &operation,
	rexlib::strided_layout &plan,
	rexlib::type_list<Out> /*output_element_types*/,
	rexlib::type_list<> /*input_element_types*/,
	rexlib::command_queue & /*queue*/,
	rexlib::program_cache * /*cache*/
) const
{
	std::vector<std::ptrdiff_t> strides;
	plan.get_strides(strides);

	return std::make_shared<sample_arange_program>(
		rexlib::scalar_value_cast<Out>(operation.get_start()),
		rexlib::scalar_value_cast<Out>(operation.get_step()),
		operation.get_count(),
		plan.get_offset(),
		strides.at(0)
	);
}

} // namespace sample
