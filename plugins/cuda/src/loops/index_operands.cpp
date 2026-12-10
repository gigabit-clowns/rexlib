// SPDX-License-Identifier: GPL-3.0-only

#include "index_operands.hpp"

#include <rexlib/core/layout/joint_layout_builder.hpp>

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The row-major strides of the index over the last axes, and none over
/// the others.
std::vector<std::ptrdiff_t> make_core_index_strides(
	span<const std::size_t> extents,
	std::size_t core_rank
)
{
	if (core_rank > extents.size())
	{
		throw std::out_of_range(
			"add_index_operands: There are fewer axes than core axes."
		);
	}

	std::vector<std::ptrdiff_t> strides(extents.size(), 0);
	std::ptrdiff_t stride = 1;
	for (std::size_t axis = extents.size(); axis > extents.size() - core_rank;)
	{
		--axis;
		strides[axis] = stride;
		stride *= static_cast<std::ptrdiff_t>(extents[axis]);
	}

	return strides;
}

} // anonymous namespace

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
	const auto strides = make_core_index_strides(extents, core_rank);
	builder.add_operand(extents, make_span(strides), 0);
}

} // namespace cuda
} // namespace rexlib
