// SPDX-License-Identifier: GPL-3.0-only

#include "radial_half_spectrum_map_maker_factory.hpp"

#include <backends/cpu/skeletons/batched_core/batched_core_operand_cores.hpp>

namespace rexlib
{
namespace cpu
{

template <typename Op, typename... Outs, typename... Ins>
inline
radial_half_spectrum_map_maker
radial_half_spectrum_map_maker_factory::operator()(
	const Op &operation,
	type_list<Outs...> /*output_types*/,
	type_list<Ins...> /*input_types*/,
	const batched_core_layout_plan &plan
) const noexcept
{
	return radial_half_spectrum_map_maker(
		operation.get_parameters().get_extent(),
		get_input_core(plan, 0).get_stride(0)
	);
}

} // namespace cpu
} // namespace rexlib
