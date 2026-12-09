// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/arithmetic/floor_divide_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/arithmetic/floor_divide_functor.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct floor_divide_kernel
	: functor_elementwise_kernel<portable::floor_divide_functor>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	floor_divide,
	elementwise_program_builder<
		ops::floor_divide_operation,
		default_kernel_factory<elementwise_element_adaptor<floor_divide_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
