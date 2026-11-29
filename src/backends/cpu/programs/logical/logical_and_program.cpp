// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/logical/logical_and_operation.hpp>

#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/numerical/boolean_cast.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <complex>

namespace rexlib
{
namespace cpu
{

namespace
{

struct logical_and_kernel
{
	template <typename T>
	void operator()(bool *result, const T *x, const T *y) const noexcept
	{
		store(result, boolean_cast(load(x)) && boolean_cast(load(y)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_ELEMENTWISE_PROGRAM_BUILDER(
	logical_and,
	ops::logical_and_operation,
	default_kernel_factory<logical_and_kernel>
);

} // namespace cpu
} // namespace rexlib
