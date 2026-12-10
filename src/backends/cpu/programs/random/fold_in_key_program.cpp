// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/random/fold_in_key_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>

#include <rexlib/backends/portable/programs/random/fold_in_key_functor.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct fold_in_key_kernel
	: functor_elementwise_kernel<portable::fold_in_key_functor>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	fold_in_key,
	elementwise_program_builder<
		ops::fold_in_key_operation,
		default_kernel_factory<elementwise_element_adaptor<fold_in_key_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
