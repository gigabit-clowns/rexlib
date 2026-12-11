// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/amin_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/reduction/amin_reducer.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct amin_kernel : reducer_reduction_kernel<portable::amin_reducer>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	amin,
	reduction_program_builder<
		ops::amin_operation,
		default_kernel_factory<reduction_element_adaptor<amin_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
