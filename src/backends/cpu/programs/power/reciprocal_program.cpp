// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/power/reciprocal_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <complex>

namespace rexlib
{
namespace cpu
{

namespace
{

struct reciprocal_kernel
{
	template <typename T>
	void operator()(T *result, const T *x) const noexcept
	{
		const auto value = load(x);

		// The one is built in the compute type so that a complex operand
		// divides a complex one rather than a scalar.
		using compute_type = decltype(value);
		store(result, compute_type(1) / value);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	reciprocal,
	elementwise_program_builder<
		ops::reciprocal_operation,
		default_kernel_factory<elementwise_element_adaptor<reciprocal_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
