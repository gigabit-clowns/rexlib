// SPDX-License-Identifier: GPL-3.0-only

#include "operand_placement.hpp"

#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/functional/reshaping.hpp>
#include <rexlib/functional/view.hpp>

#include <algorithm>
#include <cstddef>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The axis a broadcast view repeats its base along, or the rank if none.
std::size_t find_broadcast_axis(span<const std::size_t> extents) noexcept
{
	const auto found = std::find_if(
		extents.begin(),
		extents.end(),
		[] (std::size_t extent) { return extent > 1; }
	);
	return static_cast<std::size_t>(found - extents.begin());
}

slice make_forward_slice(std::size_t extent, std::ptrdiff_t step) noexcept
{
	return slice(0, extent, step);
}

slice make_reversed_slice(std::size_t extent) noexcept
{
	const auto start = extent == 0 ? 0 : static_cast<std::ptrdiff_t>(extent) - 1;
	return slice(start, extent, -1);
}

/// The view of a base through one slice per axis.
array slice_axes(array &base, const std::vector<slice> &slices)
{
	const std::vector<dynamic_subscript> subscripts(
		slices.begin(),
		slices.end()
	);
	return subarray(base, make_span(subscripts));
}

const char* get_name(operand_placement::layout layout_kind) noexcept
{
	switch (layout_kind)
	{
	case operand_placement::layout::contiguous:
		return "contiguous";
	case operand_placement::layout::strided:
		return "strided";
	case operand_placement::layout::reversed:
		return "reversed";
	case operand_placement::layout::alternating:
		return "alternating";
	case operand_placement::layout::offset:
		return "offset";
	case operand_placement::layout::transposed:
		return "transposed";
	case operand_placement::layout::broadcast:
		return "broadcast";
	}
	return "unknown";
}

const char* get_name(operand_placement::memory memory_kind) noexcept
{
	switch (memory_kind)
	{
	case operand_placement::memory::device:
		return "device memory";
	case operand_placement::memory::host:
		return "host memory";
	case operand_placement::memory::foreign_host:
		return "foreign host memory";
	}
	return "unknown memory";
}

} // anonymous namespace

operand_placement::operand_placement(
	layout layout_kind,
	memory memory_kind
) noexcept
	: m_layout(layout_kind)
	, m_memory(memory_kind)
{
}

operand_placement::layout operand_placement::get_layout() const noexcept
{
	return m_layout;
}

operand_placement::memory operand_placement::get_memory() const noexcept
{
	return m_memory;
}

bool operand_placement::applies_to(
	span<const std::size_t> extents
) const noexcept
{
	switch (m_layout)
	{
	case layout::contiguous:
	case layout::offset:
		return true;
	case layout::strided:
	case layout::reversed:
		return !extents.empty();
	case layout::alternating:
	case layout::transposed:
		return extents.size() >= 2;
	case layout::broadcast:
		return find_broadcast_axis(extents) < extents.size();
	}
	return false;
}

std::vector<std::size_t> operand_placement::get_base_extents(
	span<const std::size_t> extents
) const
{
	std::vector<std::size_t> result(extents.begin(), extents.end());
	switch (m_layout)
	{
	case layout::strided:
		for (auto &extent : result)
		{
			extent *= 2;
		}
		break;
	case layout::offset:
		result.insert(result.begin(), 2);
		break;
	case layout::transposed:
		std::reverse(result.begin(), result.end());
		break;
	case layout::broadcast:
		return get_value_extents(extents);
	default:
		break;
	}

	return result;
}

std::vector<std::size_t> operand_placement::get_value_extents(
	span<const std::size_t> extents
) const
{
	std::vector<std::size_t> result(extents.begin(), extents.end());
	if (m_layout == layout::broadcast)
	{
		const auto axis = find_broadcast_axis(extents);
		if (axis < result.size())
		{
			result[axis] = 1;
		}
	}

	return result;
}

array operand_placement::make_view(
	array &base,
	span<const std::size_t> extents
) const
{
	std::vector<slice> slices;
	switch (m_layout)
	{
	case layout::contiguous:
		return base.share();
	case layout::strided:
		for (const auto extent : extents)
		{
			slices.push_back(make_forward_slice(extent, 2));
		}
		return slice_axes(base, slices);
	case layout::reversed:
		for (const auto extent : extents)
		{
			slices.push_back(make_reversed_slice(extent));
		}
		return slice_axes(base, slices);
	case layout::alternating:
		for (std::size_t axis = 0; axis < extents.size(); ++axis)
		{
			slices.push_back(
				axis % 2 == 0 ?
					make_forward_slice(extents[axis], 1) :
					make_reversed_slice(extents[axis])
			);
		}
		return slice_axes(base, slices);
	case layout::offset:
	{
		const std::vector<dynamic_subscript> subscripts = {
			dynamic_subscript(1)
		};
		return subarray(base, make_span(subscripts));
	}
	case layout::transposed:
		return transpose(base);
	case layout::broadcast:
		return broadcast_to(base, extents);
	}

	return base.share();
}

array operand_placement::make_value_view(
	array &base,
	span<const std::size_t> extents
) const
{
	if (m_layout == layout::broadcast)
	{
		return base.share();
	}

	return make_view(base, extents);
}

std::string operand_placement::describe() const
{
	return std::string(get_name(m_layout)) + " in " + get_name(m_memory);
}

} // namespace cuda
} // namespace rexlib
