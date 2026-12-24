// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/trigonometric/sincos_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>
#include <backends/cpu/skeletons/elementwise/elementary_kernel_factory.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/trigonometric/sincos_functor.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct sincos_kernel : functor_elementwise_kernel<portable::sincos_functor>
{
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	sincos,
	elementwise_program_builder<
		ops::sincos_operation,
		elementary_kernel_factory<
			sincos_elementary_function,
			elementwise_element_adaptor<sincos_kernel>
		>
	>
);

} // namespace cpu
} // namespace rexlib
