// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_radial_average_kernel_factory.hpp"

#include <backends/cpu/skeletons/batched_core/batched_core_operand_cores.hpp>

namespace rexlib
{
namespace cpu
{

template <typename Tally>
template <typename Op, typename Out, typename... Ins>
inline
half_spectrum_radial_average_kernel<Tally, Out, Ins...>
half_spectrum_radial_average_kernel_factory<Tally>::operator()(
	const Op& /*operation*/,
	type_list<Out> /*output_types*/,
	type_list<Ins...> input_types,
	const batched_core_layout_plan &plan
) const noexcept
{
	return make_kernel<Out>(
		input_types,
		std::index_sequence_for<Ins...>(),
		plan
	);
}

template <typename Tally>
template <typename Out, typename... Ins, std::size_t... Indices>
inline
half_spectrum_radial_average_kernel<Tally, Out, Ins...>
half_spectrum_radial_average_kernel_factory<Tally>::make_kernel(
	type_list<Ins...> /*input_types*/,
	std::index_sequence<Indices...> /*indices*/,
	const batched_core_layout_plan &plan
) noexcept
{
	return half_spectrum_radial_average_kernel<Tally, Out, Ins...>(
		{{ get_input_core(plan, Indices)... }},
		get_output_core(plan, 0).get_stride(0)
	);
}

} // namespace cpu
} // namespace rexlib
