// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/power/square_operation.hpp>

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

struct square_kernel
{
	// Multiplying the element by itself rather than raising it to two
	// keeps the integer types exact and costs one multiplication.
	template <typename T>
	void operator()(T *result, const T *x) const noexcept
	{
		const auto value = load(x);
		store(result, value * value);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	square,
	elementwise_program_builder<
		ops::square_operation,
		default_kernel_factory<elementwise_element_adaptor<square_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
