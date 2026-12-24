// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/logsumexp_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/exponential_sum_kernel_factory.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>

#include <rexlib/backends/portable/programs/reduction/logsumexp_reducer.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct logsumexp_kernel
	: reducer_reduction_kernel<portable::logsumexp_reducer>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	logsumexp,
	reduction_program_builder<
		ops::logsumexp_operation,
		exponential_sum_kernel_factory<logsumexp_kernel>
	>
);

} // namespace cpu
} // namespace rexlib
