// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/arithmetic/divmod_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/arithmetic/divmod_functor.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct divmod_kernel : functor_elementwise_kernel<portable::divmod_functor>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	divmod,
	elementwise_program_builder<
		ops::divmod_operation,
		default_kernel_factory<elementwise_element_adaptor<divmod_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
