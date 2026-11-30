// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/trigonometric/atan2_operation.hpp>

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

struct atan2_kernel
{
	template <typename T>
	void operator()(T *result, const T *y, const T *x) const noexcept
	{
		using std::atan2;
		store(result, atan2(load(y), load(x)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	atan2,
	elementwise_program_builder<
		ops::atan2_operation,
		default_kernel_factory<elementwise_element_adaptor<atan2_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
