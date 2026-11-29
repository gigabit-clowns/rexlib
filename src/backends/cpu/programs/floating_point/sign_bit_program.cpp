// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/floating_point/sign_bit_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <cmath>

namespace rexlib
{
namespace cpu
{

namespace
{

struct sign_bit_kernel
{
	template <typename T>
	void operator()(bool *result, const T *x) const noexcept
	{
		using std::signbit;
		store(result, signbit(load(x)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	sign_bit,
	elementwise_program_builder<
		ops::sign_bit_operation,
		default_kernel_factory<elementwise_element_adaptor<sign_bit_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
