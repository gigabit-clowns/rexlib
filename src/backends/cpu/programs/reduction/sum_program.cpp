// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/sum_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>
#include <backends/cpu/skeletons/reduction/fold_reduction_kernel.hpp>
#include <backends/cpu/skeletons/reduction/sum_fold.hpp>

namespace rexlib
{
namespace cpu
{

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	sum,
	reduction_program_builder<
		ops::sum_operation,
		default_kernel_factory<
			reduction_element_adaptor<fold_reduction_kernel<sum_fold>>
		>
	>
);

} // namespace cpu
} // namespace rexlib
