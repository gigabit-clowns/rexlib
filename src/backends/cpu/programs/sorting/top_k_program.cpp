// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/sorting/top_k_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/top_selection/top_selection_program_builder.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/numerical/branchless_ordering.hpp>

#include <rexlib/backends/portable/programs/sorting/larger_first.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief The order of top_k, with the comparison a group is asked with.
 */
struct larger_first : portable::larger_first
{
	template <typename T>
	bool branchless(const T &x, const T &y) const noexcept
	{
		return exceeds_branchless(x, y);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	top_k,
	top_selection_program_builder<ops::top_k_operation, larger_first>
);

} // namespace cpu
} // namespace rexlib
