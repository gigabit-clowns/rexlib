// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <loops/index_operands.hpp>

#include <loops/element_index_tags.hpp>
#include <loops/flat_layout.hpp>
#include <loops/kernel_layout.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

/// The offsets of the two operands of a layout at every position, in the
/// order the kernels and launches walk them.
std::vector<std::array<std::int64_t, 2>> walk(
	const cuda::kernel_layout &layout
)
{
	std::vector<std::array<std::int64_t, 2>> result;
	for (std::size_t launch = 0; launch < layout.get_launch_count(); ++launch)
	{
		const auto flat = layout.make_flat_layout<2>(launch);
		for (std::uint64_t index = 0; index < flat.get_element_count(); ++index)
		{
			std::array<std::int64_t, 2> offsets = {
				flat.get_offset(0), flat.get_offset(1)
			};

			auto remainder = index;
			for (std::size_t axis = 0; axis < flat.get_rank(); ++axis)
			{
				const auto position = static_cast<std::int64_t>(
					remainder % flat.get_extent(axis)
				);
				remainder /= flat.get_extent(axis);
				offsets[0] += position * flat.get_stride(0, axis);
				offsets[1] += position * flat.get_stride(1, axis);
			}

			result.push_back(offsets);
		}
	}

	return result;
}

/// The layout of an operand of single bytes followed by the index within
/// its last axes.
cuda::kernel_layout make_indexed_layout(
	span<const std::size_t> extents,
	span<const std::ptrdiff_t> strides,
	std::ptrdiff_t offset,
	std::size_t core_rank
)
{
	joint_layout_builder builder;
	builder.add_operand(extents, strides, offset);
	cuda::add_index_operands(
		builder,
		extents,
		core_rank,
		cuda::core_index_tag()
	);
	const std::array<std::size_t, 2> element_sizes = { 1, 1 };

	return cuda::kernel_layout(builder.build(), make_span(element_sizes));
}

} // anonymous namespace

TEST_CASE(
	"add_index_operands should add no operand for a kernel that is handed "
	"no index",
	"[index_operands]"
)
{
	const std::array<std::size_t, 2> extents = { 2, 3 };
	const std::array<std::ptrdiff_t, 2> strides = { 3, 1 };
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(strides), 0);

	cuda::add_index_operands(
		builder,
		make_span(extents),
		1,
		cuda::no_index_tag()
	);

	CHECK( builder.build().get_number_of_operands() == 1 );
}

TEST_CASE(
	"add_index_operands should add an operand whose offset is the position "
	"along the last axis",
	"[index_operands]"
)
{
	const std::array<std::size_t, 2> extents = { 2, 3 };
	const std::array<std::ptrdiff_t, 2> strides = { 3, 1 };

	const auto layout =
		make_indexed_layout(make_span(extents), make_span(strides), 0, 1);

	const auto positions = walk(layout);
	REQUIRE( positions.size() == 6 );
	for (const auto &position : positions)
	{
		CHECK( position[1] == position[0] % 3 );
	}
}

TEST_CASE(
	"add_index_operands should count in row-major order over several last "
	"axes",
	"[index_operands]"
)
{
	const std::array<std::size_t, 3> extents = { 2, 3, 4 };
	const std::array<std::ptrdiff_t, 3> strides = { 12, 4, 1 };

	const auto layout =
		make_indexed_layout(make_span(extents), make_span(strides), 0, 2);

	const auto positions = walk(layout);
	REQUIRE( positions.size() == 24 );
	for (const auto &position : positions)
	{
		CHECK( position[1] == position[0] % 12 );
	}
}

TEST_CASE(
	"add_index_operands should give every element the index zero when "
	"there are no core axes",
	"[index_operands]"
)
{
	const std::array<std::size_t, 2> extents = { 2, 3 };
	const std::array<std::ptrdiff_t, 2> strides = { 3, 1 };

	const auto layout =
		make_indexed_layout(make_span(extents), make_span(strides), 0, 0);

	const auto positions = walk(layout);
	REQUIRE( positions.size() == 6 );
	for (const auto &position : positions)
	{
		CHECK( position[1] == 0 );
	}
}

TEST_CASE(
	"add_index_operands should keep the index of every element when the "
	"axes are walked in another order",
	"[index_operands]"
)
{
	// The last axis is the outer one in memory, and reversed: the element at
	// (i, j) is at 4 + i - 2 j, so that i is the parity of the offset and j
	// is (4 + i - offset) / 2.
	const std::array<std::size_t, 2> extents = { 2, 3 };
	const std::array<std::ptrdiff_t, 2> strides = { 1, -2 };

	const auto layout =
		make_indexed_layout(make_span(extents), make_span(strides), 4, 1);

	const auto positions = walk(layout);
	REQUIRE( positions.size() == 6 );
	for (const auto &position : positions)
	{
		const auto first = position[0] % 2;
		CHECK( position[1] == (4 + first - position[0]) / 2 );
	}
}

TEST_CASE(
	"add_index_operands should keep the index across the launches of a "
	"layout with more axes than a kernel walks",
	"[index_operands]"
)
{
	// Axes of two elements whose strides alternate in sign, so that no two
	// of them merge. The index is over the last three, which the bits 0 to
	// 2 of the position hold once each reversed axis is turned back.
	const std::size_t rank = cuda::flat_layout<1>::max_rank + 3;
	const std::vector<std::size_t> extents(rank, 2);
	std::vector<std::ptrdiff_t> strides(rank);
	std::ptrdiff_t offset = 0;
	std::ptrdiff_t stride = 1;
	std::int64_t reversed_bits = 0;
	for (std::size_t axis = rank; axis-- > 0;)
	{
		const bool is_reversed = axis % 2 != 0;
		strides[axis] = is_reversed ? -stride : stride;
		offset += is_reversed ? stride : 0;
		reversed_bits += is_reversed ? stride : 0;
		stride *= 2;
	}

	const auto layout =
		make_indexed_layout(make_span(extents), make_span(strides), offset, 3);

	REQUIRE( layout.get_launch_count() > 1 );
	const auto positions = walk(layout);
	REQUIRE( positions.size() == std::size_t(1) << rank );
	for (const auto &position : positions)
	{
		CHECK( position[1] == ((position[0] ^ reversed_bits) & 7) );
	}
}

TEST_CASE(
	"add_index_operands should refuse more core axes than there are axes",
	"[index_operands]"
)
{
	const std::array<std::size_t, 2> extents = { 2, 3 };
	const std::array<std::ptrdiff_t, 2> strides = { 3, 1 };
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(strides), 0);

	CHECK_THROWS_AS(
		cuda::add_index_operands(
			builder,
			make_span(extents),
			3,
			cuda::core_index_tag()
		),
		std::out_of_range
	);
}
