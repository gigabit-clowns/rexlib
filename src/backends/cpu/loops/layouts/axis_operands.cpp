// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/loops/layouts/axis_operands.hpp>

#include <core/layout/axis_values.hpp>

#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>

#include <sstream>
#include <stdexcept>
#include <vector>

namespace rexlib
{
namespace cpu
{

namespace
{

void add_along(
	joint_layout_builder &builder,
	const strided_layout &layout,
	span<const std::size_t> axes,
	std::ptrdiff_t offset
)
{
	const auto rank = layout.get_rank();
	for (const auto axis : axes)
	{
		if (axis >= rank)
		{
			std::ostringstream oss;
			oss << "Axis " << axis << " is out of range for an operand of "
				<< "rank " << rank << ".";
			throw std::out_of_range(oss.str());
		}
	}

	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	layout.get_extents(extents);
	layout.get_strides(strides);

	const auto axis_extents = select_axes(make_span(extents), axes);
	const auto axis_strides = select_axes(make_span(strides), axes);
	builder.add_operand(
		make_span(axis_extents),
		make_span(axis_strides),
		offset
	);
}

} // anonymous namespace

void add_operand_along(
	joint_layout_builder &builder,
	const strided_layout &layout,
	span<const std::size_t> axes
)
{
	add_along(builder, layout, axes, layout.get_offset());
}

void add_displacement_along(
	joint_layout_builder &builder,
	const strided_layout &layout,
	span<const std::size_t> axes
)
{
	add_along(builder, layout, axes, 0);
}

} // namespace cpu
} // namespace rexlib
