// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/arithmetic/modulo_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/backends/portable/numerical/floor_division.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct modulo_kernel
{
	template <typename T>
	void operator()(T *result, const T *x, const T *y) const noexcept
	{
		store(result, portable::floor_mod(load(x), load(y)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	modulo,
	elementwise_program_builder<
		ops::modulo_operation,
		default_kernel_factory<elementwise_element_adaptor<modulo_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
