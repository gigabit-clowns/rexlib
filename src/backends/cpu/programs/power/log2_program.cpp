// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/power/log2_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>
#include <backends/cpu/skeletons/elementwise/elementary_kernel_factory.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/elementwise/functor_elementwise_kernel.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/power/log2_functor.hpp>

#include <type_traits>

namespace rexlib
{
namespace cpu
{

namespace
{

struct log2_kernel : functor_elementwise_kernel<portable::log2_functor>
{
};

using log2_function = std::integral_constant<
	unary_elementary_function,
	unary_elementary_function::log2
>;

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	log2,
	elementwise_program_builder<
		ops::log2_operation,
		elementary_kernel_factory<
			log2_function,
			elementwise_element_adaptor<log2_kernel>
		>
	>
);

} // namespace cpu
} // namespace rexlib
