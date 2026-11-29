// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/product_operation.hpp>

#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/skeletons/reduction/fold_reduction_kernel.hpp>
#include <backends/cpu/numerical/arithmetic.hpp>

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
		return product_of(accumulator, value);
	}

	template <typename T>
	static T identity() noexcept
	{
		return T(1);
	}
};

} // anonymous namespace

REXLIB_REGISTER_REDUCTION_PROGRAM_BUILDER(
	product,
	ops::product_operation,
	default_kernel_factory<fold_reduction_kernel<product_fold>>
);

} // namespace cpu
} // namespace rexlib
