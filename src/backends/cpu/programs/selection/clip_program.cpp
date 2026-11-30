// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/selection/clip_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/ordering.hpp>
#include <backends/cpu/numerical/load_store.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct clip_kernel
{
	template <typename T>
	void operator()(
		T *result,
		const T *value,
		const T *lower,
		const T *upper
	) const noexcept
	{
		const auto bounded_below = maximum_of(load(value), load(lower));
		store(result, minimum_of(bounded_below, load(upper)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	clip,
	elementwise_program_builder<
		ops::clip_operation,
		default_kernel_factory<elementwise_element_adaptor<clip_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
