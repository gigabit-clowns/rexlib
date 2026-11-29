// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/rounding/round_operation.hpp>

#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/numerical/rounding.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct round_kernel
{
	template <typename T>
	void operator()(T *result, const T *x) const noexcept
	{
		store(result, round_half_to_even(load(x)));
	}
};

} // anonymous namespace

REXLIB_REGISTER_ELEMENTWISE_PROGRAM_BUILDER(
	round,
	ops::round_operation,
	default_kernel_factory<round_kernel>
);

} // namespace cpu
} // namespace rexlib
