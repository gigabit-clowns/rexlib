// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/rounding/trunc_operation.hpp>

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

struct trunc_kernel
{
	template <typename T>
	void operator()(T *result, const T *x) const noexcept
	{
		using std::trunc;
		store(result, trunc(load(x)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	trunc,
	elementwise_program_builder<
		ops::trunc_operation,
		default_kernel_factory<elementwise_element_adaptor<trunc_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
