// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/compare/less_equal_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/compare/less_equal_functor.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct less_equal_kernel
	: functor_elementwise_kernel<portable::less_equal_functor>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	less_equal,
	elementwise_program_builder<
		ops::less_equal_operation,
		default_kernel_factory<elementwise_element_adaptor<less_equal_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
