// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/trigonometric/cosh_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <cmath>
#include <complex>

namespace rexlib
{
namespace cpu
{

namespace
{

struct cosh_kernel
{
	template <typename T>
	void operator()(T *result, const T *x) const noexcept
	{
		using std::cosh;
		store(result, cosh(load(x)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	cosh,
	elementwise_program_builder<
		ops::cosh_operation,
		default_kernel_factory<elementwise_element_adaptor<cosh_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
