// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/trigonometric/asinh_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>
#include <backends/cpu/skeletons/elementwise/elementary_kernel_factory.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/trigonometric/asinh_functor.hpp>

#include <type_traits>

namespace rexlib
{
namespace cpu
{

namespace
{

struct asinh_kernel : functor_elementwise_kernel<portable::asinh_functor>
{
};

using asinh_function = std::integral_constant<
	unary_elementary_function,
	unary_elementary_function::asinh
>;

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	asinh,
	elementwise_program_builder<
		ops::asinh_operation,
		elementary_kernel_factory<
			asinh_function,
			elementwise_element_adaptor<asinh_kernel>
		>
	>
);

} // namespace cpu
} // namespace rexlib
