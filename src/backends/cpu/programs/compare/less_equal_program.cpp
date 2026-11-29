// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/compare/less_equal_operation.hpp>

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

struct less_equal_kernel
{
	void operator()(bool *result, const bool *x, const bool *y) const noexcept
	{
		store(result, !load(x) || load(y));
	}

	template <typename T>
	void operator()(bool *result, const T *x, const T *y) const noexcept
	{
		store(result, load(x) <= load(y));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	less_equal,
	elementwise_program_builder<
		ops::less_equal_operation,
		default_kernel_factory<elementwise_element_adaptor<less_equal_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
