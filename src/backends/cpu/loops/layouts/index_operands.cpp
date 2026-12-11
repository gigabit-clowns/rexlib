// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/loops/layouts/index_operands.hpp>

#include <rexlib/core/layout/counter_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>

#include <array>

namespace rexlib
{
namespace cpu
{

void add_index_operands(
	joint_layout_builder& /*builder*/,
	span<const std::size_t> /*extents*/,
	no_index_tag
) noexcept
{
	// No index to be added.
}

void add_index_operands(
	joint_layout_builder &builder,
	span<const std::size_t> extents,
	linear_index_tag
)
{
	builder.add_operand(make_counter_layout(extents));
}

void add_index_operands(
	joint_layout_builder &builder,
	span<const std::size_t> extents,
	multidimensional_index_tag
)
{
	for (std::size_t axis = 0; axis < extents.size(); ++axis)
	{
		const std::array<std::size_t, 1> counted = { axis };
		builder.add_operand(make_counter_layout(extents, make_span(counted)));
	}
}

} // namespace cpu
} // namespace rexlib
