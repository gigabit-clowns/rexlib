// SPDX-License-Identifier: GPL-3.0-only

#include "core_map_kernel_factory.hpp"

#include <rexlib/core/operation/shape_rule/core_input_indices.hpp>

#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename MakerFactory, typename CoreIndexing>
template <typename Op, typename... Outs, typename... Ins>
inline
auto core_map_kernel_factory<MakerFactory, CoreIndexing>::operator()(
	const Op &operation,
	type_list<Outs...> output_types,
	type_list<Ins...> input_types,
	const batched_core_layout_plan &plan
) const
{
	auto maker = m_maker_factory(operation, output_types, input_types, plan);

	using kernel_type = core_map_kernel<
		decltype(maker),
		CoreIndexing,
		type_list<Outs...>,
		type_list<Ins...>,
		typename core_input_indices<typename Op::shape_rule_type>::type
	>;
	return kernel_type(std::move(maker), plan.get_core_count());
}

} // namespace cpu
} // namespace rexlib
