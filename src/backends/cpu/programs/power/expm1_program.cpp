// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/power/expm1_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/power/expm1_functor.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct expm1_kernel : functor_elementwise_kernel<portable::expm1_functor>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	expm1,
	elementwise_program_builder<
		ops::expm1_operation,
		default_kernel_factory<elementwise_element_adaptor<expm1_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
