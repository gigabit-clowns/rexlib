// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extraction_program_builder.hpp"

#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volumes.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extraction_functor.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extraction_kernel_factory.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/hardware/functor_program.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/skeletons/batched_core/make_batched_core_plan.hpp>

#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename Op>
inline
prepared_volume_plan<batched_core_layout_plan>
slice_extraction_program_builder<Op>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	return {
		make_batched_core_plan<Op, no_index_tag>(
			operation,
			output_descriptors,
			input_descriptors
		),
		input_descriptors[0]
	};
}

template <typename Op>
template <typename... Outs, typename... Ins>
inline
std::shared_ptr<program> slice_extraction_program_builder<Op>::make_program(
	const Op &operation,
	prepared_volume_plan<batched_core_layout_plan> &plan,
	type_list<Outs...> output_element_types,
	type_list<Ins...> input_element_types,
	command_queue& /*queue*/,
	program_cache *cache
) const
{
	using real_type = typename type_list_element<1, type_list<Ins...>>::type;

	auto kernel = slice_extraction_kernel_factory()(
		operation,
		output_element_types,
		input_element_types,
		plan.layout
	);
	return make_functor_program(
		slice_extraction_functor<real_type>(
			std::move(kernel),
			std::move(plan.layout),
			std::move(plan.volume),
			find_prepared_slice_volumes<real_type>(cache)
		),
		output_element_types,
		input_element_types
	);
}

} // namespace cpu
} // namespace rexlib
