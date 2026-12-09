// SPDX-License-Identifier: GPL-3.0-only

#include "test_views.hpp"

#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/reshaping.hpp>
#include <rexlib/functional/view.hpp>

#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The view of a set of subscripts.
std::function<array(array&)> view_subscripts(
	std::vector<dynamic_subscript> subscripts
)
{
	return [subscripts = std::move(subscripts)] (array &base)
	{
		return subarray(base, make_span(subscripts));
	};
}

/// Axes that no two of can be merged, more than a kernel walks.
view_case make_high_rank_case()
{
	std::vector<std::size_t> extents;
	std::vector<dynamic_subscript> subscripts;
	for (std::size_t axis = 0; axis < 19; ++axis)
	{
		extents.push_back(2);
		subscripts.emplace_back(
			axis % 2 == 0 ? slice(0, 2, 1) : slice(1, 2, -1)
		);
	}

	return {
		"above the rank of a kernel",
		std::move(extents),
		view_subscripts(std::move(subscripts))
	};
}

void list(
	std::vector<std::size_t> &positions,
	const std::vector<std::size_t> &extents,
	const std::vector<std::ptrdiff_t> &strides,
	std::size_t axis,
	std::ptrdiff_t position
)
{
	if (axis == extents.size())
	{
		positions.push_back(static_cast<std::size_t>(position));
		return;
	}

	for (std::size_t i = 0; i < extents[axis]; ++i)
	{
		list(
			positions,
			extents,
			strides,
			axis + 1,
			position + static_cast<std::ptrdiff_t>(i) * strides[axis]
		);
	}
}

} // anonymous namespace

std::vector<view_case> make_view_cases()
{
	const auto whole = view_subscripts({});
	return {
		{ "contiguous", { 3, 5 }, whole },
		{
			"strided",
			{ 6, 5 },
			view_subscripts({ slice(0, 3, 2), slice(1, 2, 2) })
		},
		{
			"reversed",
			{ 3, 5 },
			view_subscripts({ slice(2, 3, -1), slice(4, 5, -1) })
		},
		{ "offset", { 4, 5 }, view_subscripts({ dynamic_subscript(1) }) },
		{
			"transposed",
			{ 4, 3 },
			[] (array &base) { return transpose(base); }
		},
		{ "scalar", {}, whole },
		{ "empty", { 0, 4 }, whole },
		make_high_rank_case(),
	};
}

array_descriptor make_descriptor(
	const std::vector<std::size_t> &extents,
	numerical_type type
)
{
	return array_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		type
	);
}

std::vector<std::size_t> list_elements(const strided_layout &layout)
{
	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	layout.get_extents(extents);
	layout.get_strides(strides);

	std::vector<std::size_t> result;
	if (layout.compute_element_count() != 0)
	{
		list(result, extents, strides, 0, layout.get_offset());
	}

	return result;
}

std::vector<bool> mark_elements(
	const strided_layout &layout,
	std::size_t count
)
{
	std::vector<bool> result(count, false);
	for (const auto position : list_elements(layout))
	{
		result.at(position) = true;
	}

	return result;
}

} // namespace cuda
} // namespace rexlib
