// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <loops/host_copy.hpp>
#include <loops/kernel_layout.hpp>

#include <rexlib/core/layout/joint_layout_builder.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <vector>

using namespace rexlib;

namespace
{

cuda::kernel_layout make_layout(
	span<const std::size_t> extents,
	span<const std::ptrdiff_t> destination_strides,
	std::ptrdiff_t destination_offset,
	span<const std::ptrdiff_t> source_strides,
	std::ptrdiff_t source_offset,
	std::size_t element_size
)
{
	joint_layout_builder builder;
	builder.add_operand(extents, destination_strides, destination_offset);
	builder.add_operand(extents, source_strides, source_offset);
	const std::array<std::size_t, 2> sizes = { element_size, element_size };
	return cuda::kernel_layout(builder.build(), make_span(sizes));
}

} // anonymous namespace

TEST_CASE(
	"copy_on_host should copy a contiguous layout",
	"[host_copy]"
)
{
	const std::array<std::size_t, 2> extents = { 3, 4 };
	const std::array<std::ptrdiff_t, 2> strides = { 4, 1 };
	const auto layout = make_layout(
		make_span(extents),
		make_span(strides),
		0,
		make_span(strides),
		0,
		sizeof(std::int16_t)
	);
	std::vector<std::int16_t> source(12);
	std::iota(source.begin(), source.end(), std::int16_t(1));
	std::vector<std::int16_t> destination(12, 0);

	cuda::copy_on_host(
		layout,
		sizeof(std::int16_t),
		destination.data(),
		source.data()
	);

	CHECK( destination == source );
}

TEST_CASE(
	"copy_on_host should copy between strided, reversed and offset layouts",
	"[host_copy]"
)
{
	// The destination is the transpose of a 3 x 4 matrix, read from every
	// other column of a reversed 3 x 8 one.
	const std::array<std::size_t, 2> extents = { 3, 4 };
	const std::array<std::ptrdiff_t, 2> destination_strides = { 1, 3 };
	const std::array<std::ptrdiff_t, 2> source_strides = { -8, 2 };
	const auto layout = make_layout(
		make_span(extents),
		make_span(destination_strides),
		0,
		make_span(source_strides),
		16,
		sizeof(double)
	);
	std::vector<double> source(24);
	std::iota(source.begin(), source.end(), 0.0);
	std::vector<double> destination(12, -1.0);

	cuda::copy_on_host(layout, sizeof(double), destination.data(), source.data());

	for (std::size_t i = 0; i < 3; ++i)
	{
		for (std::size_t j = 0; j < 4; ++j)
		{
			CHECK( destination[i + 3 * j] == source[16 - 8 * i + 2 * j] );
		}
	}
}

TEST_CASE(
	"copy_on_host should repeat a broadcast source",
	"[host_copy]"
)
{
	const std::array<std::size_t, 2> extents = { 2, 3 };
	const std::array<std::ptrdiff_t, 2> destination_strides = { 3, 1 };
	const std::array<std::ptrdiff_t, 2> source_strides = { 0, 1 };
	const auto layout = make_layout(
		make_span(extents),
		make_span(destination_strides),
		0,
		make_span(source_strides),
		0,
		sizeof(std::uint8_t)
	);
	const std::vector<std::uint8_t> source = { 7, 8, 9 };
	std::vector<std::uint8_t> destination(6, 0);

	cuda::copy_on_host(
		layout,
		sizeof(std::uint8_t),
		destination.data(),
		source.data()
	);

	CHECK( destination == std::vector<std::uint8_t>{ 7, 8, 9, 7, 8, 9 } );
}

TEST_CASE(
	"copy_on_host should copy a layout of more axes than a kernel walks",
	"[host_copy]"
)
{
	// Every other axis of the source reversed, so that none merge.
	constexpr std::size_t rank = cuda::flat_layout<2>::max_rank + 3;
	std::vector<std::size_t> extents(rank, 2);
	std::vector<std::ptrdiff_t> destination_strides(rank);
	std::vector<std::ptrdiff_t> source_strides(rank);
	std::ptrdiff_t source_offset = 0;
	for (std::size_t axis = 0; axis < rank; ++axis)
	{
		const auto stride = std::ptrdiff_t(1) << (rank - 1 - axis);
		destination_strides[axis] = stride;
		source_strides[axis] = axis % 2 == 0 ? stride : -stride;
		if (axis % 2 != 0)
		{
			source_offset += stride;
		}
	}
	const auto layout = make_layout(
		make_span(extents),
		make_span(destination_strides),
		0,
		make_span(source_strides),
		source_offset,
		sizeof(std::uint32_t)
	);
	REQUIRE( layout.get_launch_count() > 1 );

	const std::size_t count = std::size_t(1) << rank;
	std::vector<std::uint32_t> source(count);
	std::iota(source.begin(), source.end(), 0U);
	std::vector<std::uint32_t> destination(count, 0);

	cuda::copy_on_host(
		layout,
		sizeof(std::uint32_t),
		destination.data(),
		source.data()
	);

	// Element i of the destination comes from i with the bits of the
	// reversed axes flipped.
	std::size_t flipped = 0;
	for (std::size_t axis = 1; axis < rank; axis += 2)
	{
		flipped |= std::size_t(1) << (rank - 1 - axis);
	}
	std::size_t wrong = 0;
	for (std::size_t i = 0; i < count; ++i)
	{
		wrong += destination[i] != source[i ^ flipped];
	}
	CHECK( wrong == 0 );
}

TEST_CASE(
	"copy_on_host should leave a destination that is its source as it is",
	"[host_copy]"
)
{
	const std::array<std::size_t, 1> extents = { 5 };
	const std::array<std::ptrdiff_t, 1> strides = { 2 };
	const auto layout = make_layout(
		make_span(extents),
		make_span(strides),
		0,
		make_span(strides),
		0,
		sizeof(float)
	);
	std::vector<float> values(10);
	std::iota(values.begin(), values.end(), 0.0F);
	const auto expected = values;

	cuda::copy_on_host(layout, sizeof(float), values.data(), values.data());

	CHECK( values == expected );
}
