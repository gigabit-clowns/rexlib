// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/arithmetic/subtract_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/backends/portable/numerical/arithmetic.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct subtract_kernel
{
	template <typename T>
	void operator()(T *result, const T *x, const T *y) const noexcept
	{
		store(result, portable::difference_of(load(x), load(y)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	subtract,
	elementwise_program_builder<
		ops::subtract_operation,
		default_kernel_factory<elementwise_element_adaptor<subtract_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
