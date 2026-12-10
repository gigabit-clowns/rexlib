// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/bitwise/bitwise_and_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/bitwise/bitwise_and_functor.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct bitwise_and_kernel
	: functor_elementwise_kernel<portable::bitwise_and_functor>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	bitwise_and,
	elementwise_program_builder<
		ops::bitwise_and_operation,
		default_kernel_factory<elementwise_element_adaptor<bitwise_and_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
