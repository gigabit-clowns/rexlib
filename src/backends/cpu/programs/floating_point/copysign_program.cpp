// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/floating_point/copysign_operation.hpp>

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

struct copysign_kernel
{
	template <typename T>
	void operator()(
		T *result,
		const T *magnitude,
		const T *sign
	) const noexcept
	{
		using std::copysign;
		store(result, copysign(load(magnitude), load(sign)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	copysign,
	elementwise_program_builder<
		ops::copysign_operation,
		default_kernel_factory<elementwise_element_adaptor<copysign_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
