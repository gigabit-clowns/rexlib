// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/trigonometric/atanh_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>
#include <backends/cpu/skeletons/elementwise/elementary_kernel_factory.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/trigonometric/atanh_functor.hpp>

#include <type_traits>

namespace rexlib
{
namespace cpu
{

namespace
{

struct atanh_kernel : functor_elementwise_kernel<portable::atanh_functor>
{
};

using atanh_function = std::integral_constant<
	unary_elementary_function,
	unary_elementary_function::atanh
>;

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	atanh,
	elementwise_program_builder<
		ops::atanh_operation,
		elementary_kernel_factory<
			atanh_function,
			elementwise_element_adaptor<atanh_kernel>
		>
	>
);

} // namespace cpu
} // namespace rexlib
