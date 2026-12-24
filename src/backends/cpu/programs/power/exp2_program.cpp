// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/power/exp2_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>
#include <backends/cpu/skeletons/elementwise/elementary_kernel_factory.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/power/exp2_functor.hpp>

#include <type_traits>

namespace rexlib
{
namespace cpu
{

namespace
{

struct exp2_kernel : functor_elementwise_kernel<portable::exp2_functor>
{
};

using exp2_function = std::integral_constant<
	unary_elementary_function,
	unary_elementary_function::exp2
>;

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	exp2,
	elementwise_program_builder<
		ops::exp2_operation,
		elementary_kernel_factory<
			exp2_function,
			elementwise_element_adaptor<exp2_kernel>
		>
	>
);

} // namespace cpu
} // namespace rexlib
