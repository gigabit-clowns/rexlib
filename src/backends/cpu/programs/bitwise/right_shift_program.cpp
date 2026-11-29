// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/bitwise/right_shift_operation.hpp>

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

struct right_shift_kernel
{
	template <typename T>
	void operator()(T *result, const T *value, const T *count) const noexcept
	{
		store(result, static_cast<T>(load(value) >> load(count)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	right_shift,
	elementwise_program_builder<
		ops::right_shift_operation,
		default_kernel_factory<elementwise_element_adaptor<right_shift_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
