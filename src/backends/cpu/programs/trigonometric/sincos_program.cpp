// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/trigonometric/sincos_operation.hpp>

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

struct sincos_kernel
{
	// One load of the angle serves both results, which is the reason the
	// operation exists beside sin and cos rather than being spelled as
	// the two of them.
	template <typename T>
	void operator()(T *sine, T *cosine, const T *x) const noexcept
	{
		using std::sin;
		using std::cos;

		const auto angle = load(x);
		store(sine, sin(angle));
		store(cosine, cos(angle));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	sincos,
	elementwise_program_builder<
		ops::sincos_operation,
		default_kernel_factory<elementwise_element_adaptor<sincos_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
