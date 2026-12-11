// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/mean_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/reduction/mean_reducer.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct mean_kernel : reducer_reduction_kernel<portable::mean_reducer>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	mean,
	reduction_program_builder<
		ops::mean_operation,
		default_kernel_factory<reduction_element_adaptor<mean_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
