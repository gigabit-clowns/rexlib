// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/power/exp2_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/power/exp2_functor.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct exp2_kernel : functor_elementwise_kernel<portable::exp2_functor>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	exp2,
	elementwise_program_builder<
		ops::exp2_operation,
		default_kernel_factory<elementwise_element_adaptor<exp2_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
