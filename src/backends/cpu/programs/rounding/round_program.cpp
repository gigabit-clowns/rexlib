// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/rounding/round_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/numerical/rounding.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct round_kernel
{
	template <typename T>
	void operator()(T *result, const T *x) const noexcept
	{
		store(result, round_half_to_even(load(x)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	round,
	elementwise_program_builder<
		ops::round_operation,
		default_kernel_factory<elementwise_element_adaptor<round_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
