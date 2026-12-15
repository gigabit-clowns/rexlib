// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <loops/kernel_layout.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

/// The positions of a layout in the order the kernels and launches walk them.
template <std::size_t Operands>
std::vector<std::array<std::int64_t, Operands>> walk(
	const cuda::kernel_layout &layout
)
{
	std::vector<std::array<std::int64_t, Operands>> result;
	for (std::size_t launch = 0; launch < layout.get_launch_count(); ++launch)
	{
		const auto flat = layout.make_flat_layout<Operands>(launch);
		for (std::uint64_t index = 0; index < flat.get_element_count(); ++index)
		{
			std::array<std::int64_t, Operands> offsets;
			for (std::size_t operand = 0; operand < Operands; ++operand)
			{
				offsets[operand] = flat.get_offset(operand);
			}

			auto remainder = index;
			for (std::size_t axis = 0; axis < flat.get_rank(); ++axis)
			{
				const auto position = static_cast<std::int64_t>(
					remainder % flat.get_extent(axis)
				);
				remainder /= flat.get_extent(axis);
				for (std::size_t operand = 0; operand < Operands; ++operand)
				{
					offsets[operand] += position * flat.get_stride(operand, axis);
				}
			}

			result.push_back(offsets);
		}
	}

	return result;
}

} // anonymous namespace

TEST_CASE(
	"a kernel_layout should hand a contiguous layout to one linear launch",
	"[kernel_layout]"
)
{
	const std::array<std::size_t, 3> extents = { 2, 3, 4 };
	const std::array<std::ptrdiff_t, 3> strides = { 12, 4, 1 };
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(strides), 5);
	const std::array<std::size_t, 1> sizes = { 8 };

	const cuda::kernel_layout layout(builder.build(), make_span(sizes));

	REQUIRE( layout.get_number_of_operands() == 1 );
	CHECK( layout.get_rank() == 1 );
	CHECK( layout.get_kernel_rank() == 1 );
	CHECK( layout.get_kernel_element_count() == 24 );
	REQUIRE( layout.get_launch_count() == 1 );

	const auto flat = layout.make_flat_layout<1>(0);
	CHECK( flat.get_rank() == 1 );
	CHECK( flat.get_extent(0) == 24 );
	CHECK( flat.get_offset(0) == 40 );
	CHECK( flat.get_stride(0, 0) == 8 );
}

TEST_CASE(
	"a kernel_layout should keep its strides in bytes of each operand",
	"[kernel_layout]"
)
{
	// The destination is transposed, and the source a reversed row
	// broadcast along the other axis.
	const std::array<std::size_t, 2> extents = { 3, 4 };
	const std::array<std::ptrdiff_t, 2> destination_strides = { 1, 3 };
	const std::array<std::ptrdiff_t, 2> source_strides = { 0, -1 };
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(destination_strides), 0);
	builder.add_operand(make_span(extents), make_span(source_strides), 3);
	const std::array<std::size_t, 2> sizes = { 4, 2 };

	const cuda::kernel_layout layout(builder.build(), make_span(sizes));

	REQUIRE( layout.get_kernel_rank() == 2 );
	REQUIRE( layout.get_launch_count() == 1 );

	// Every element is visited once, wherever the walk starts.
	std::vector<std::array<std::int64_t, 2>> expected;
	for (std::int64_t i = 0; i < 3; ++i)
	{
		for (std::int64_t j = 0; j < 4; ++j)
		{
			expected.push_back({ (i + 3 * j) * 4, (3 - j) * 2 });
		}
	}
	auto visited = walk<2>(layout);
	std::sort(expected.begin(), expected.end());
	std::sort(visited.begin(), visited.end());
	CHECK( visited == expected );
}

TEST_CASE(
	"a kernel_layout should hand a scalar to one launch of one element",
	"[kernel_layout]"
)
{
	joint_layout_builder builder;
	builder.add_operand({}, {}, 7);
	const std::array<std::size_t, 1> sizes = { 2 };

	const cuda::kernel_layout layout(builder.build(), make_span(sizes));

	CHECK( layout.get_rank() == 0 );
	CHECK( layout.get_kernel_rank() == 0 );
	CHECK( layout.get_kernel_element_count() == 1 );
	REQUIRE( layout.get_launch_count() == 1 );

	const auto flat = layout.make_flat_layout<1>(0);
	CHECK( flat.get_rank() == 0 );
	CHECK( flat.get_element_count() == 1 );
	CHECK( flat.get_offset(0) == 14 );
}

TEST_CASE(
	"a kernel_layout should have no launch for an empty layout",
	"[kernel_layout]"
)
{
	const std::array<std::size_t, 2> extents = { 3, 0 };
	const std::array<std::ptrdiff_t, 2> strides = { 0, 1 };
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(strides), 0);
	const std::array<std::size_t, 1> sizes = { 4 };

	const cuda::kernel_layout layout(builder.build(), make_span(sizes));

	CHECK( layout.get_launch_count() == 0 );
}

TEST_CASE(
	"a kernel_layout should walk the axes beyond a kernel's on the host",
	"[kernel_layout]"
)
{
	// Reversing every other axis keeps any two from being merged.
	constexpr std::size_t rank = cuda::flat_layout<1>::max_rank + 3;
	std::vector<std::size_t> extents(rank, 2);
	std::vector<std::ptrdiff_t> strides(rank);
	std::ptrdiff_t offset = 0;
	for (std::size_t axis = 0; axis < rank; ++axis)
	{
		const auto stride = std::ptrdiff_t(1) << axis;
		strides[rank - 1 - axis] = axis % 2 == 0 ? stride : -stride;
		if (axis % 2 != 0)
		{
			offset += stride;
		}
	}
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(strides), offset);
	const std::array<std::size_t, 1> sizes = { 1 };

	const cuda::kernel_layout layout(builder.build(), make_span(sizes));

	REQUIRE( layout.get_rank() == rank );
	CHECK( layout.get_kernel_rank() == cuda::flat_layout<1>::max_rank );
	CHECK(
		layout.get_kernel_element_count() ==
		std::uint64_t(1) << cuda::flat_layout<1>::max_rank
	);
	CHECK( layout.get_launch_count() == 8 );

	// Every byte of the operand, once.
	const auto visited = walk<1>(layout);
	std::vector<bool> seen(std::size_t(1) << rank, false);
	for (const auto &offsets : visited)
	{
		REQUIRE( offsets[0] >= 0 );
		REQUIRE( std::size_t(offsets[0]) < seen.size() );
		CHECK_FALSE( seen[std::size_t(offsets[0])] );
		seen[std::size_t(offsets[0])] = true;
	}
	CHECK( visited.size() == seen.size() );
}

TEST_CASE(
	"a kernel_layout should take one element size per operand",
	"[kernel_layout]"
)
{
	const std::array<std::size_t, 1> extents = { 3 };
	const std::array<std::ptrdiff_t, 1> strides = { 1 };
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(strides), 0);
	const auto joint = builder.build();
	const std::array<std::size_t, 2> sizes = { 4, 4 };

	CHECK_THROWS_AS(
		cuda::kernel_layout(joint, make_span(sizes)),
		std::invalid_argument
	);
}

TEST_CASE(
	"a kernel_layout should tell which operands are dense",
	"[kernel_layout]"
)
{
	// A contiguous destination and a reversed source.
	const std::array<std::size_t, 2> extents = { 2, 3 };
	const std::array<std::ptrdiff_t, 2> destination_strides = { 3, 1 };
	const std::array<std::ptrdiff_t, 2> source_strides = { -3, -1 };
	joint_layout_builder builder;
	builder.add_operand(
		make_span(extents),
		make_span(destination_strides),
		0
	);
	builder.add_operand(make_span(extents), make_span(source_strides), 5);
	const std::array<std::size_t, 2> sizes = { 4, 4 };

	const cuda::kernel_layout layout(builder.build(), make_span(sizes));

	CHECK( layout.get_element_count() == 6 );
	CHECK( layout.is_dense(0, 4) );
	CHECK_FALSE( layout.is_dense(1, 4) );
	CHECK_FALSE( layout.is_dense(0, 8) );
}

TEST_CASE(
	"a kernel_layout should hold a single element densely",
	"[kernel_layout]"
)
{
	const std::array<std::size_t, 2> extents = { 1, 1 };
	const std::array<std::ptrdiff_t, 2> strides = { 7, 3 };
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(strides), 2);
	const std::array<std::size_t, 1> sizes = { 8 };

	const cuda::kernel_layout layout(builder.build(), make_span(sizes));

	CHECK( layout.is_dense(0, 8) );
}

TEST_CASE(
	"a kernel_layout should lay out a staged operand densely in its walk",
	"[kernel_layout]"
)
{
	// A transposed destination keeps the source's walk from being merged.
	const std::array<std::size_t, 2> extents = { 3, 4 };
	const std::array<std::ptrdiff_t, 2> destination_strides = { 1, 3 };
	const std::array<std::ptrdiff_t, 2> source_strides = { 8, 1 };
	joint_layout_builder builder;
	builder.add_operand(
		make_span(extents),
		make_span(destination_strides),
		0
	);
	builder.add_operand(make_span(extents), make_span(source_strides), 2);
	const std::array<std::size_t, 2> sizes = { 4, 2 };
	const cuda::kernel_layout layout(builder.build(), make_span(sizes));

	const auto staged = layout.with_dense_operand(1, 2);

	REQUIRE( staged.get_rank() == layout.get_rank() );
	CHECK( staged.compute_offset(1, 0) == 0 );
	CHECK( staged.compute_offset(0, 0) == layout.compute_offset(0, 0) );

	// The staged operand holds element i of the walk at 2 i bytes, and the
	// other operand is walked as before.
	const auto original = walk<2>(layout);
	const auto dense = walk<2>(staged);
	REQUIRE( dense.size() == original.size() );
	for (std::size_t i = 0; i < dense.size(); ++i)
	{
		CHECK( dense[i][0] == original[i][0] );
		CHECK( dense[i][1] == static_cast<std::int64_t>(2 * i) );
	}
}

namespace
{

/// Check that a packed operand reads, at every position of the walk, the
/// element of its buffer that the packed offset of the operand names there.
void check_packed(
	const cuda::kernel_layout &layout,
	std::size_t operand,
	std::size_t element_size
)
{
	const auto packed = layout.with_packed_operand(operand, element_size);
	const auto original = walk<3>(layout);
	const auto walked = walk<3>(packed);
	const auto size = static_cast<std::int64_t>(element_size);
	const auto count = static_cast<std::int64_t>(
		layout.get_packed_count(operand)
	);

	REQUIRE( walked.size() == original.size() );
	std::vector<bool> seen(static_cast<std::size_t>(count), false);
	for (std::size_t i = 0; i < walked.size(); ++i)
	{
		const auto offset = walked[i][operand];
		REQUIRE( offset % size == 0 );
		const auto index = offset / size;
		REQUIRE( index >= 0 );
		REQUIRE( index < count );
		seen[static_cast<std::size_t>(index)] = true;
		CHECK(
			layout.compute_packed_offset(
				operand,
				static_cast<std::size_t>(index)
			) == original[i][operand]
		);
		for (std::size_t other = 0; other < 3; ++other)
		{
			if (other != operand)
			{
				CHECK( walked[i][other] == original[i][other] );
			}
		}
	}
	CHECK( std::all_of(seen.begin(), seen.end(), [] (bool b) { return b; }) );
}

} // anonymous namespace

TEST_CASE(
	"a kernel_layout should pack an operand broadcast against a batch into "
	"its positions, in the order of the walk",
	"[kernel_layout]"
)
{
	// Slices of batch (K, B) = (2, 3), transposed so that the axes are not
	// merged, from volumes of batch (K, 1) and transforms of batch (B).
	const std::array<std::size_t, 2> extents = { 2, 3 };
	const std::array<std::ptrdiff_t, 2> slice_strides = { 1, 2 };
	const std::array<std::ptrdiff_t, 2> volume_strides = { 5, 0 };
	const std::array<std::ptrdiff_t, 2> transform_strides = { 0, 7 };
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(slice_strides), 0);
	builder.add_operand(make_span(extents), make_span(volume_strides), 3);
	builder.add_operand(make_span(extents), make_span(transform_strides), 1);
	const std::array<std::size_t, 3> sizes = { 8, 16, 4 };
	const cuda::kernel_layout layout(builder.build(), make_span(sizes));

	CHECK( layout.get_packed_count(1) == 2 );
	CHECK( layout.compute_packed_offset(1, 0) == 3 * 16 );
	CHECK( layout.compute_packed_offset(1, 1) == 8 * 16 );
	CHECK( layout.get_packed_count(2) == 3 );
	CHECK( layout.get_packed_count(0) == 6 );
	check_packed(layout, 1, 8);
	check_packed(layout, 2, 8);
	check_packed(layout, 0, 4);
}

TEST_CASE(
	"a kernel_layout should pack an operand reversed and broadcast along a "
	"middle axis",
	"[kernel_layout]"
)
{
	const std::array<std::size_t, 3> extents = { 2, 3, 4 };
	const std::array<std::ptrdiff_t, 3> output_strides = { 1, 8, 2 };
	const std::array<std::ptrdiff_t, 3> volume_strides = { -4, 0, 1 };
	const std::array<std::ptrdiff_t, 3> other_strides = { 0, 1, 0 };
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(output_strides), 0);
	builder.add_operand(make_span(extents), make_span(volume_strides), 4);
	builder.add_operand(make_span(extents), make_span(other_strides), 0);
	const std::array<std::size_t, 3> sizes = { 8, 8, 8 };
	const cuda::kernel_layout layout(builder.build(), make_span(sizes));

	CHECK( layout.get_packed_count(1) == 8 );
	CHECK( layout.get_packed_count(2) == 3 );
	check_packed(layout, 1, 8);
	check_packed(layout, 2, 16);
}

TEST_CASE(
	"a kernel_layout should pack an operand broadcast along every axis into "
	"one position, and one of a layout of no element into none",
	"[kernel_layout]"
)
{
	const std::array<std::size_t, 2> extents = { 2, 3 };
	const std::array<std::ptrdiff_t, 2> output_strides = { 3, 1 };
	const std::array<std::ptrdiff_t, 2> broadcast_strides = { 0, 0 };
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(output_strides), 0);
	builder.add_operand(make_span(extents), make_span(broadcast_strides), 9);
	builder.add_operand(make_span(extents), make_span(output_strides), 0);
	const std::array<std::size_t, 3> sizes = { 8, 8, 8 };
	const cuda::kernel_layout layout(builder.build(), make_span(sizes));

	CHECK( layout.get_packed_count(1) == 1 );
	CHECK( layout.compute_packed_offset(1, 0) == 72 );
	check_packed(layout, 1, 8);

	const std::array<std::size_t, 2> empty_extents = { 2, 0 };
	joint_layout_builder empty_builder;
	empty_builder.add_operand(
		make_span(empty_extents), make_span(output_strides), 0
	);
	const std::array<std::size_t, 1> empty_sizes = { 8 };
	const cuda::kernel_layout empty(
		empty_builder.build(), make_span(empty_sizes)
	);

	CHECK( empty.get_packed_count(0) == 0 );
}
