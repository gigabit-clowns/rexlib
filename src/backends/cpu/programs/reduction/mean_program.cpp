// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/mean_operation.hpp>

#include <rexlib/core/numerical/numerical_cast.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>
#include <backends/cpu/skeletons/reduction/fold_reduction_kernel.hpp>
#include <backends/cpu/skeletons/reduction/sum_fold.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief Total the elements, then divide by how many there were.
 *
 * An average is a sum with a post processing, so it inherits the sum and
 * replaces only the step that writes the answer out. The division happens
 * once per output element rather than once per element folded, which is
 * what keeps it off the hot loop.
 *
 * The accumulator is the inexact counterpart of the operand type, which the
 * operation's own rule already asks for, so an integer array averages in
 * float64 and no separate decision about precision is made here.
 */
class mean_kernel : public fold_reduction_kernel<sum_fold>
{
public:
	template <typename U, typename Accumulator>
	void finalize(
		U *result,
		const Accumulator &total,
		std::size_t count
	) const noexcept
	{
		// An average of nothing is a division of zero by zero, which the
		// inexact result type answers with a not-a-number, as NumPy does.
		store(result, total / numerical_cast<Accumulator>(count));
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	mean,
	reduction_program_builder<
		ops::mean_operation,
		default_kernel_factory<reduction_element_adaptor<mean_kernel>>
	>
);

} // namespace cpu
} // namespace rexlib
