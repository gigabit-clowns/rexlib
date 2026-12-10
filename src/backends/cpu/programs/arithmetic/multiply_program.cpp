// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/arithmetic/multiply_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/arithmetic/multiply_functor.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct multiply_kernel : functor_elementwise_kernel<portable::multiply_functor>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	multiply,
	elementwise_program_builder<
		ops::multiply_operation,
		default_kernel_factory<elementwise_element_adaptor<multiply_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
