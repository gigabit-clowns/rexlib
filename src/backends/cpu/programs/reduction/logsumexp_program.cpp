// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/logsumexp_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>
#include <backends/cpu/skeletons/reduction/logsumexp_kernel.hpp>

namespace rexlib
{
namespace cpu
{

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	logsumexp,
	reduction_program_builder<
		ops::logsumexp_operation,
		default_kernel_factory<reduction_element_adaptor<logsumexp_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
