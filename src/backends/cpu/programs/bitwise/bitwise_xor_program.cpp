// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/bitwise/bitwise_xor_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/bitwise/bitwise_xor_functor.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct bitwise_xor_kernel
	: functor_elementwise_kernel<portable::bitwise_xor_functor>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	bitwise_xor,
	elementwise_program_builder<
		ops::bitwise_xor_operation,
		default_kernel_factory<elementwise_element_adaptor<bitwise_xor_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
