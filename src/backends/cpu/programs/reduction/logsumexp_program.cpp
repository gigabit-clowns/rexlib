// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/logsumexp_operation.hpp>

#include <rexlib/core/platform/constexpr.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/reduction/logsumexp_reducer.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

/// Folded serially: an element adds its exponential in the type the input
/// is computed in, where a merge of lanes would rescale in double.
struct logsumexp_kernel
	: reducer_reduction_kernel<portable::logsumexp_reducer>
{
	static REXLIB_CONST_CONSTEXPR bool reassociable_fold = false;
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	logsumexp,
	reduction_program_builder<
		ops::logsumexp_operation,
		default_kernel_factory<reduction_element_adaptor<logsumexp_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
