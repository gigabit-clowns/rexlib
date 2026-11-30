// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/any_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>
#include <backends/cpu/skeletons/reduction/boolean_lift.hpp>
#include <backends/cpu/skeletons/reduction/fold_reduction_kernel.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

struct disjunction_fold
{
	bool operator()(bool accumulator, bool value) const noexcept
	{
		return accumulator || value;
	}

	// A disjunction of nothing holds of nothing.
	template <typename T>
	static T identity() noexcept
	{
		return false;
	}
};

using any_kernel = fold_reduction_kernel<disjunction_fold, boolean_lift>;

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	any,
	reduction_program_builder<
		ops::any_operation,
		default_kernel_factory<reduction_element_adaptor<any_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
