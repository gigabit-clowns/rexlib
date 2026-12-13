// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_radial_average_kernel_factory.hpp"

#include <backends/cpu/skeletons/batched_core/batched_core_operand_cores.hpp>

namespace rexlib
{
namespace cpu
{

template <typename Op, typename T>
inline
half_spectrum_radial_average_kernel<T>
half_spectrum_radial_average_kernel_factory::operator()(
	const Op& /*operation*/,
	type_list<T> /*output_types*/,
	type_list<T> /*input_types*/,
	const batched_core_layout_plan &plan
) const noexcept
{
	return half_spectrum_radial_average_kernel<T>(
		get_input_core(plan, 0),
		get_output_core(plan, 0).get_stride(0)
	);
}

} // namespace cpu
} // namespace rexlib
