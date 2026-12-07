// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/sorting/top_k_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/numerical/ordering.hpp>
#include <backends/cpu/skeletons/top_selection/top_selection_program_builder.hpp> // editorconfig-checker-disable-line

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief The order that puts the larger of two values first.
 *
 * A not-a-number goes before every number, as argmax has it.
 */
struct larger_first
{
	template <typename T>
	bool operator()(const T &x, const T &y) const noexcept
	{
		return exceeds(x, y);
	}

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
