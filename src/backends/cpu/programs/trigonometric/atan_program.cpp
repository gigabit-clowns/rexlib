// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/trigonometric/atan_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>
#include <backends/cpu/skeletons/elementwise/elementary_kernel_factory.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/trigonometric/atan_functor.hpp>

#include <type_traits>

namespace rexlib
{
namespace cpu
{

namespace
{

struct atan_kernel : functor_elementwise_kernel<portable::atan_functor>
{
};

using atan_function = std::integral_constant<
	unary_elementary_function,
	unary_elementary_function::atan
>;

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	atan,
	elementwise_program_builder<
		ops::atan_operation,
		elementary_kernel_factory<
			atan_function,
			elementwise_element_adaptor<atan_kernel>
		>
	>
);

} // namespace cpu
} // namespace rexlib
