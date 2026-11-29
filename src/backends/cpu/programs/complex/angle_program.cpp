// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/complex/angle_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <complex>

namespace rexlib
{
namespace cpu
{

namespace
{

struct angle_kernel
{
	// std::arg is defined for the real types as well, where it answers
	// for the point on the real axis: zero to the right of the origin and
	// half a turn to the left of it. That is what NumPy reports, so both
	// overloads compute the same way and differ only in the operand they
	// take, the result being real either way.
	template <typename T>
	void operator()(T *result, const T *x) const noexcept
	{
		store(result, std::arg(load(x)));
	}

	template <typename T>
	void operator()(T *result, const std::complex<T> *x) const noexcept
	{
		store(result, std::arg(load(x)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	angle,
	elementwise_program_builder<
		ops::angle_operation,
		default_kernel_factory<elementwise_element_adaptor<angle_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
