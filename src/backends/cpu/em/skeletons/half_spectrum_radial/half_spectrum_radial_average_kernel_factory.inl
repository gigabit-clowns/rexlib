// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_radial_average_kernel_factory.hpp"

#include <backends/cpu/skeletons/batched_core/batched_core_operand_cores.hpp>

namespace rexlib
{
namespace cpu
{

template <typename Tally>
template <typename Op, typename Out, typename In>
inline
half_spectrum_radial_average_kernel<Tally, Out, In>
half_spectrum_radial_average_kernel_factory<Tally>::operator()(
	const Op& /*operation*/,
	type_list<Out> /*output_types*/,
	type_list<In> /*input_types*/,
	const batched_core_layout_plan &plan
) const noexcept
{
	return half_spectrum_radial_average_kernel<Tally, Out, In>(
		get_input_core(plan, 0),
		get_output_core(plan, 0).get_stride(0)
	);
}

} // namespace cpu
} // namespace rexlib
