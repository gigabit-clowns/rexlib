// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/argmax_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>
#include <backends/cpu/skeletons/reduction/extremum_locator_kernel.hpp>

#include <rexlib/backends/portable/numerical/ordering.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief Locate the largest element along the reduced axes.
 *
 * The same ordering amax takes the largest element by, asked which of two
 * elements won rather than for the element itself: a not-a-number wins, and
 * a tie goes to the smallest index.
 */
struct maximum_order
{
	template <typename T>
	bool operator()(const T &candidate, const T &best) const noexcept
	{
		return portable::exceeds(candidate, best);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	argmax,
	linear_indexed_reduction_program_builder<
		ops::argmax_operation,
		default_kernel_factory<
			reduction_element_adaptor<extremum_locator_kernel<maximum_order>>
		>
	>
);

} // namespace cpu
} // namespace rexlib
