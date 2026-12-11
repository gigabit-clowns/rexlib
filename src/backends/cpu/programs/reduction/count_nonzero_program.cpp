// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/count_nonzero_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/reduction/count_nonzero_reducer.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct count_nonzero_kernel
	: reducer_reduction_kernel<portable::count_nonzero_reducer>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	count_nonzero,
	reduction_program_builder<
		ops::count_nonzero_operation,
		default_kernel_factory<reduction_element_adaptor<count_nonzero_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
