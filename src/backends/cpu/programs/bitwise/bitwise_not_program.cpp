// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/bitwise/bitwise_not_operation.hpp>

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

struct bitwise_not_kernel
{
	template <typename T>
	void operator()(T *result, const T *x) const noexcept
	{
		store(result, static_cast<T>(~load(x)));
	}

	void operator()(bool *result, const bool *x) const noexcept
	{
		store(result, !load(x));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	bitwise_not,
	elementwise_program_builder<
		ops::bitwise_not_operation,
		default_kernel_factory<elementwise_element_adaptor<bitwise_not_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
