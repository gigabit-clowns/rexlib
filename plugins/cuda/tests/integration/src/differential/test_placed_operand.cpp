// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "../test_fixture.hpp"
#include "operand_placement.hpp"
#include "placed_operand.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/creation.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

using namespace rexlib;
using rexlib::cuda::operand_placement;
using rexlib::cuda::placed_operand;

namespace
{

using placement_layout = operand_placement::layout;
using placement_memory = operand_placement::memory;

/// The values 0, 1, 2... of some extents, as int32 in host memory.
array make_counting(
	const std::vector<std::size_t> &extents,
	const execution_context &context
)
{
	std::size_t count = 1;
	for (const auto extent : extents)
	{
		count *= extent;
	}

	const auto values = arange(
		0,
		static_cast<std::int32_t>(count),
		numerical_type::int32,
		memory_resource_affinity::host,
		context
	);
	auto result = empty(
		make_contiguous_array_descriptor(make_span(extents), numerical_type::int32),
		memory_resource_affinity::host,
		context
	);
	std::memcpy(
		get_host_data(array_ref(result)),
		get_host_data(const_array_ref(values)),
		count * sizeof(std::int32_t)
	);
	return result;
}

std::vector<std::int32_t> to_int32(const std::vector<unsigned char> &bytes)
{
	std::vector<std::int32_t> result(bytes.size() / sizeof(std::int32_t));
	std::memcpy(result.data(), bytes.data(), bytes.size());
	return result;
}

} // anonymous namespace

TEST_CASE(
	"placed_operand should put values where its view reaches and 77 "
	"elsewhere",
	"[placed_operand][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::vector<std::size_t> extents = { 3, 5 };
	const auto layout_kind = GENERATE(
		placement_layout::contiguous,
		placement_layout::strided,
		placement_layout::reversed,
		placement_layout::alternating,
		placement_layout::offset,
		placement_layout::transposed
	);
	const auto memory_kind = GENERATE(
		placement_memory::device,
		placement_memory::host,
		placement_memory::foreign_host
	);
	const operand_placement placement(layout_kind, memory_kind);
	INFO( placement.describe() );
	const auto values = make_counting(extents, context);

	const placed_operand operand(
		values,
		make_span(extents),
		placement,
		context,
		context
	);

	const auto base = to_int32(operand.read_base(context));
	const auto positions = operand.list_view_positions();
	REQUIRE( positions.size() == 15 );
	std::vector<std::int32_t> expected(base.size(), 77);
	for (std::size_t i = 0; i < positions.size(); ++i)
	{
		REQUIRE( positions[i] < expected.size() );
		expected[positions[i]] = static_cast<std::int32_t>(i);
	}
	CHECK( base == expected );
}

TEST_CASE(
	"placed_operand should write the values of a broadcast view once",
	"[placed_operand][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::vector<std::size_t> extents = { 3, 5 };
	const operand_placement placement(
		placement_layout::broadcast,
		placement_memory::device
	);
	const auto values = make_counting({ 1, 5 }, context);

	const placed_operand operand(
		values,
		make_span(extents),
		placement,
		context,
		context
	);

	CHECK(
		to_int32(operand.read_base(context)) ==
		std::vector<std::int32_t>{ 0, 1, 2, 3, 4 }
	);
	const auto positions = operand.list_view_positions();
	REQUIRE( positions.size() == 15 );
	CHECK( positions[5] == 0 );
	CHECK( positions[14] == 4 );
}

TEST_CASE(
	"placed_operand should set every element of an operand without values "
	"to 77",
	"[placed_operand][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::vector<std::size_t> extents = { 2, 3 };
	const operand_placement placement(
		placement_layout::strided,
		placement_memory::host
	);

	const placed_operand integers(
		numerical_type::int32,
		make_span(extents),
		placement,
		context,
		context
	);
	const placed_operand booleans(
		numerical_type::boolean,
		make_span(extents),
		placement,
		context,
		context
	);

	CHECK(
		to_int32(integers.read_base(context)) ==
		std::vector<std::int32_t>(24, 77)
	);
	CHECK(
		booleans.read_base(context) == std::vector<unsigned char>(24, 1)
	);
}

TEST_CASE(
	"placed_operand should take an array as its base and its view",
	"[placed_operand][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();

	const placed_operand operand(make_counting({ 2, 2 }, context));

	CHECK(
		to_int32(operand.read_base(context)) ==
		std::vector<std::int32_t>{ 0, 1, 2, 3 }
	);
	CHECK(
		operand.list_view_positions() == std::vector<std::size_t>{ 0, 1, 2, 3 }
	);
}

TEST_CASE(
	"placed_operand should read an empty base as no bytes",
	"[placed_operand][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();
	const std::vector<std::size_t> extents = { 0, 4 };
	const operand_placement placement(
		placement_layout::reversed,
		placement_memory::device
	);

	const placed_operand operand(
		numerical_type::float64,
		make_span(extents),
		placement,
		context,
		context
	);

	CHECK( operand.read_base(context).empty() );
	CHECK( operand.list_view_positions().empty() );
}
