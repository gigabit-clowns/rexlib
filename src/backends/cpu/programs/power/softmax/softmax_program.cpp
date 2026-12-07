// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/power/softmax_operation.hpp>

#include "softmax_map_kernel.hpp"
#include "softmax_reduction_kernel.hpp"
#include "softmax_statistics.hpp"

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/skeletons/reduce_map/reduce_map_program_builder.hpp>

namespace rexlib
{
namespace cpu
{

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	softmax,
	reduce_map_program_builder<
		ops::softmax_operation,
		softmax_statistics,
		default_kernel_factory<
			reduction_element_adaptor<softmax_reduction_kernel>
		>,
		default_kernel_factory<softmax_map_kernel>
	>
);

} // namespace cpu
} // namespace rexlib
