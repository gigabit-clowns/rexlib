// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/product_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>
#include <backends/cpu/skeletons/reduction/fold_reduction_kernel.hpp>

#include <rexlib/backends/portable/numerical/arithmetic.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct product_fold
{
	template <typename T>
	T operator()(const T &accumulator, const T &value) const noexcept
	{
		return portable::product_of(accumulator, value);
	}

	template <typename T>
	static T identity() noexcept
	{
		return T(1);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	product,
	reduction_program_builder<
		ops::product_operation,
		default_kernel_factory<
			reduction_element_adaptor<fold_reduction_kernel<product_fold>>
		>
	>
);

} // namespace cpu
} // namespace rexlib
