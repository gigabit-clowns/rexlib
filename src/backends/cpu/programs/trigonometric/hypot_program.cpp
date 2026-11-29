// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/trigonometric/hypot_operation.hpp>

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

struct hypot_kernel
{
	template <typename T>
	void operator()(T *result, const T *x, const T *y) const noexcept
	{
		using std::hypot;
		store(result, hypot(load(x), load(y)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	hypot,
	elementwise_program_builder<
		ops::hypot_operation,
		default_kernel_factory<elementwise_element_adaptor<hypot_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
