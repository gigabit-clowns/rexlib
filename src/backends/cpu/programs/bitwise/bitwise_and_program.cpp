// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/bitwise/bitwise_and_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct bitwise_and_kernel
{
	template <typename T>
	void operator()(T *result, const T *x, const T *y) const noexcept
	{
		store(result, static_cast<T>(load(x) & load(y)));
	}

	void operator()(bool *result, const bool *x, const bool *y) const noexcept
	{
		store(result, load(x) && load(y));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	bitwise_and,
	elementwise_program_builder<
		ops::bitwise_and_operation,
		default_kernel_factory<elementwise_element_adaptor<bitwise_and_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
