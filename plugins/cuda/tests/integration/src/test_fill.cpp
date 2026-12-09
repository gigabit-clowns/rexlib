// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include "test_fixture.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/reshaping.hpp>
#include <rexlib/functional/view.hpp>

#include <cstddef>
#include <cstring>
#include <functional>
#include <string>
#include <utility>
#include <vector>

using namespace rexlib;

namespace
{

/// An array of some extents, and the view of it a test fills.
struct fill_case
{
	std::string name;
	std::vector<std::size_t> extents;
	std::function<array(array&)> make_view;
};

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
fill_case make_high_rank_case()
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

std::vector<fill_case> make_fill_cases()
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

/// Mark the elements of a buffer a layout reaches.
void mark(
	std::vector<bool> &marks,
	const std::vector<std::size_t> &extents,
	const std::vector<std::ptrdiff_t> &strides,
	std::size_t axis,
	std::ptrdiff_t position
)
{
	if (axis == extents.size())
	{
		marks.at(static_cast<std::size_t>(position)) = true;
		return;
	}

	for (std::size_t i = 0; i < extents[axis]; ++i)
	{
		mark(
			marks,
			extents,
			strides,
			axis + 1,
			position + static_cast<std::ptrdiff_t>(i) * strides[axis]
		);
	}
}

std::vector<bool> mark_layout(const strided_layout &layout, std::size_t count)
{
	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	layout.get_extents(extents);
	layout.get_strides(strides);

	std::vector<bool> result(count, false);
	if (layout.compute_element_count() != 0)
	{
		mark(result, extents, strides, 0, layout.get_offset());
	}

	return result;
}

} // anonymous namespace

TEST_CASE(
	"fill should set the elements a view of page locked memory reaches",
	"[cuda][fill]"
)
{
	cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto type_index = GENERATE(
		range(std::size_t(0), static_cast<std::size_t>(numerical_type::count))
	);
	const auto type = static_cast<numerical_type>(type_index);
	const auto element_size = get_size(type);
	const scalar_value value(3);
	INFO( to_string(type) );

	// The bytes the CPU writes for the same value.
	const auto reference = full(
		make_descriptor({}, type),
		memory_resource_affinity::host,
		value,
		fixture.get_cpu_context()
	);
	const auto *expected = static_cast<const unsigned char*>(
		get_host_data(reference)
	);
	const std::vector<unsigned char> zero(element_size, 0);

	for (auto &test : make_fill_cases())
	{
		INFO( test.name );

		auto base = zeros(
			make_descriptor(test.extents, type),
			memory_resource_affinity::host,
			fixture.get_context()
		);
		const auto count = base.get_descriptor().get_layout()
			.compute_element_count();

		auto view = test.make_view(base);
		fill(view, value, fixture.get_context());

		const auto marks =
			mark_layout(view.get_descriptor().get_layout(), count);
		const auto *data = static_cast<const unsigned char*>(
			get_host_data(const_array_ref(base))
		);
		// The first element that is wrong, if any.
		std::size_t wrong = count;
		for (std::size_t i = 0; i < count && wrong == count; ++i)
		{
			const auto *wanted = marks[i] ? expected : zero.data();
			if (std::memcmp(data + i * element_size, wanted, element_size) != 0)
			{
				wrong = i;
			}
		}
		CHECK( wrong == count );
	}
}
