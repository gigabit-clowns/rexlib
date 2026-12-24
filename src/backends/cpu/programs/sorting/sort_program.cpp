// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/sorting/sort_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/numerical/branchless_ordering.hpp>
#include <backends/cpu/skeletons/sort/value_sort_entry.hpp>
#include <backends/cpu/skeletons/sort/sort_program_builder.hpp>

#include <rexlib/backends/portable/programs/sorting/smaller_first.hpp>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief The order of sort, with the comparison a merge takes.
 */
struct smaller_first : portable::smaller_first
{
	template <typename T>
	bool branchless(const T &x, const T &y) const noexcept
	{
		return exceeds_branchless(y, x);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	sort,
	sort_program_builder<
		ops::sort_operation,
		smaller_first,
		value_sort_entry
	>
);

} // namespace cpu
} // namespace rexlib
