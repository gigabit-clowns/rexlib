// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/logical/logical_xor_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/boolean_cast.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <complex>

namespace rexlib
{
namespace cpu
{

namespace
{

struct logical_xor_kernel
{
	// Inequality of two truth values is their exclusive or, and is
	// spelled that way because C++ has no logical ^^.
	template <typename T>
	void operator()(bool *result, const T *x, const T *y) const noexcept
	{
		store(result, boolean_cast(load(x)) != boolean_cast(load(y)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	logical_xor,
	elementwise_program_builder<
		ops::logical_xor_operation,
		default_kernel_factory<elementwise_element_adaptor<logical_xor_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
