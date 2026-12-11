// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/argmin_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>

#include <rexlib/backends/portable/programs/reduction/argmin_reducer.hpp>
#include <rexlib/core/platform/constexpr.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief The kernel of argmin, which folds each run serially.
 *
 * Its merge is exact in any order, so lanes would give the same index, but
 * an accumulator of a value and an index costs more to deal out over lanes
 * than serial folding of a run does.
 */
struct argmin_kernel : reducer_reduction_kernel<portable::argmin_reducer>
{
	static REXLIB_CONST_CONSTEXPR bool reassociable_fold = false;
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	argmin,
	linear_indexed_reduction_program_builder<
		ops::argmin_operation,
		default_kernel_factory<reduction_element_adaptor<argmin_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
