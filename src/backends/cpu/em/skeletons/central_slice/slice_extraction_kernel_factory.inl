// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extraction_kernel_factory.hpp"

#include <backends/cpu/skeletons/batched_core/batched_core_operand_cores.hpp>

namespace rexlib
{
namespace cpu
{

template <typename Op, typename T>
inline
slice_extraction_kernel<T> slice_extraction_kernel_factory::operator()(
	const Op &operation,
	type_list<std::complex<T>> /*output_types*/,
	type_list<std::complex<T>, T, T> /*input_types*/,
	const batched_core_layout_plan &plan
) const
{
	return slice_extraction_kernel<T>(
		operation.get_window(),
		get_output_core(plan, 0),
		get_input_core(plan, 0),
		get_input_core(plan, 1),
		get_input_core(plan, 2).get_stride(0)
	);
}

} // namespace cpu
} // namespace rexlib
