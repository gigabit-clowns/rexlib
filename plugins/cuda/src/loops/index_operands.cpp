// SPDX-License-Identifier: GPL-3.0-only

#include "index_operands.hpp"

#include <rexlib/core/layout/counter_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>

#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace rexlib
{
namespace cuda
{

void add_index_operands(
	joint_layout_builder& /*builder*/,
	span<const std::size_t> /*extents*/,
	std::size_t /*core_rank*/,
	no_index_tag
) noexcept
{
	// No index to be added.
}

void add_index_operands(
	joint_layout_builder &builder,
	span<const std::size_t> extents,
	std::size_t core_rank,
	core_index_tag
)
{
	if (core_rank > extents.size())
	{
		throw std::out_of_range(
			"add_index_operands: There are fewer axes than core axes."
		);
	}

	std::vector<std::size_t> core_axes(core_rank);
	std::iota(core_axes.begin(), core_axes.end(), extents.size() - core_rank);
	builder.add_operand(make_counter_layout(extents, make_span(core_axes)));
}

} // namespace cuda
} // namespace rexlib
