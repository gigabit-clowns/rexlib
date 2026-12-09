// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/arithmetic/divmod_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/backends/portable/numerical/floor_division.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct divmod_kernel
{
	// Both results come from one pass over the operands, which is the
	// whole point of the operation existing beside floor_divide and
	// modulo rather than being spelled as the two of them.
	template <typename T>
	void operator()(
		T *quotient,
		T *remainder,
		const T *x,
		const T *y
	) const noexcept
	{
		const auto dividend = load(x);
		const auto divisor = load(y);
		store(quotient, portable::floor_div(dividend, divisor));
		store(remainder, portable::floor_mod(dividend, divisor));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	divmod,
	elementwise_program_builder<
		ops::divmod_operation,
		default_kernel_factory<elementwise_element_adaptor<divmod_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
