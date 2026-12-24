// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/trigonometric/hypot_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>
#include <backends/cpu/skeletons/elementwise/elementary_kernel_factory.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/trigonometric/hypot_functor.hpp>

#include <type_traits>

namespace rexlib
{
namespace cpu
{

namespace
{

struct hypot_kernel : functor_elementwise_kernel<portable::hypot_functor>
{
};

using hypot_function = std::integral_constant<
	binary_elementary_function,
	binary_elementary_function::hypot
>;

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	hypot,
	elementwise_program_builder<
		ops::hypot_operation,
		elementary_kernel_factory<
			hypot_function,
			elementwise_element_adaptor<hypot_kernel>
		>
	>
);

} // namespace cpu
} // namespace rexlib
