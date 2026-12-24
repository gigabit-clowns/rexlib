// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/trigonometric/atan2_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>
#include <backends/cpu/skeletons/elementwise/elementary_kernel_factory.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/trigonometric/atan2_functor.hpp>

#include <type_traits>

namespace rexlib
{
namespace cpu
{

namespace
{

struct atan2_kernel : functor_elementwise_kernel<portable::atan2_functor>
{
};

using atan2_function = std::integral_constant<
	binary_elementary_function,
	binary_elementary_function::atan2
>;

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	atan2,
	elementwise_program_builder<
		ops::atan2_operation,
		elementary_kernel_factory<
			atan2_function,
			elementwise_element_adaptor<atan2_kernel>
		>
	>
);

} // namespace cpu
} // namespace rexlib
