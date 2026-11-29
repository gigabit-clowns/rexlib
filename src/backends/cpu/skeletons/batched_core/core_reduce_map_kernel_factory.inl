// SPDX-License-Identifier: GPL-3.0-only

#include "core_reduce_map_kernel_factory.hpp"

#include <backends/cpu/skeletons/batched_core/core_reduction_layout_plan.hpp>

#include <rexlib/core/meta/index_array.hpp>
#include <rexlib/core/operation/shape_rule/core_input_indices.hpp>

#include <tuple>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <
	typename KernelFactory,
	typename ReductionIndexing,
	typename CoreIndexing
>
template <typename Op, typename... Outs, typename... Ins>
inline
auto core_reduce_map_kernel_factory<
	KernelFactory,
	ReductionIndexing,
	CoreIndexing
>::operator()(
	const Op &operation,
	type_list<Outs...> output_types,
	type_list<Ins...> input_types,
	const batched_core_layout_plan &plan
) const
{
	using core_inputs_type =
		typename core_input_indices<typename Op::shape_rule_type>::type;

	auto kernel = m_kernel_factory(operation, output_types, input_types, plan);
	using inner_kernel_type = decltype(kernel);
	using kernel_type = core_reduce_map_kernel<
		inner_kernel_type,
		ReductionIndexing,
		CoreIndexing,
		type_list<Outs...>,
		type_list<Ins...>,
		core_inputs_type
	>;

	const auto core_inputs = make_index_array(core_inputs_type());
	return kernel_type(
		std::move(kernel),
		core_reduction_layout_plan(
			plan,
			make_span(core_inputs.data(), core_inputs.size()),
			std::tuple_size<
				typename inner_kernel_type::statistics_type
			>::value,
			ReductionIndexing()
		),
		plan.get_core_count()
	);
}

} // namespace cpu
} // namespace rexlib
