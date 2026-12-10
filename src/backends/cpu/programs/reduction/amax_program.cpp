// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/amax_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>
#include <backends/cpu/skeletons/reduction/fold_reduction_kernel.hpp>

#include <rexlib/backends/portable/numerical/ordering.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief The larger of two elements, an unordered one winning.
 *
 * No identity, deliberately. The lowest representable value would serve as
 * one for every type this operation admits, but answering an empty reduction
 * with it would be inventing a largest element where there is none. Leaving
 * it out makes the loop reject that case, which is the same answer NumPy
 * gives.
 */
struct maximum_fold
{
	template <typename T>
	T operator()(const T &accumulator, const T &value) const noexcept
	{
		return portable::maximum_of(accumulator, value);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	amax,
	reduction_program_builder<
		ops::amax_operation,
		default_kernel_factory<
			reduction_element_adaptor<fold_reduction_kernel<maximum_fold>>
		>
	>
);

} // namespace cpu
} // namespace rexlib
