// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "../test_fixture.hpp"
#include "operand_placement.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/creation.hpp>

#include <cstddef>
#include <tuple>
#include <vector>

using namespace rexlib;
using rexlib::cuda::operand_placement;

namespace
{

using placement_layout = operand_placement::layout;
using placement_memory = operand_placement::memory;

operand_placement make_placement(placement_layout layout_kind)
{
	return operand_placement(layout_kind, placement_memory::device);
}

std::vector<std::size_t> get_extents(const strided_layout &layout)
{
	std::vector<std::size_t> result;
	layout.get_extents(result);
	return result;
}

std::vector<std::ptrdiff_t> get_strides(const strided_layout &layout)
{
	std::vector<std::ptrdiff_t> result;
	layout.get_strides(result);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"operand_placement should hold its layout and its memory",
	"[operand_placement][cpu]"
)
{
	const operand_placement placement(
		placement_layout::reversed,
		placement_memory::foreign_host
	);

	CHECK( placement.get_layout() == placement_layout::reversed );
	CHECK( placement.get_memory() == placement_memory::foreign_host );
	CHECK( placement.describe() == "reversed in foreign host memory" );
}

TEST_CASE(
	"applies_to should tell the layouts that differ from a contiguous view",
	"[operand_placement][cpu]"
)
{
	const std::vector<std::size_t> scalar;
	const std::vector<std::size_t> row = { 5 };
	const std::vector<std::size_t> single = { 1, 1 };
	const std::vector<std::size_t> matrix = { 3, 5 };
	const auto layout_kind = GENERATE(
		placement_layout::contiguous,
		placement_layout::strided,
		placement_layout::reversed,
		placement_layout::alternating,
		placement_layout::offset,
		placement_layout::transposed,
		placement_layout::broadcast
	);
	const auto placement = make_placement(layout_kind);
	const bool rank_one = layout_kind != placement_layout::alternating &&
		layout_kind != placement_layout::transposed;
	const bool any_rank =
		layout_kind == placement_layout::contiguous ||
		layout_kind == placement_layout::offset;

	CHECK( placement.applies_to(make_span(scalar)) == any_rank );
	CHECK( placement.applies_to(make_span(row)) == rank_one );
	CHECK(
		placement.applies_to(make_span(single)) ==
		(layout_kind != placement_layout::broadcast)
	);
	CHECK( placement.applies_to(make_span(matrix)) );
}

TEST_CASE(
	"get_base_extents should give the extents of the base of a layout",
	"[operand_placement][cpu]"
)
{
	const std::vector<std::size_t> extents = { 3, 5 };
	using expectation = std::tuple<placement_layout, std::vector<std::size_t>>;
	const auto test = GENERATE(
		expectation{ placement_layout::contiguous, { 3, 5 } },
		expectation{ placement_layout::strided, { 6, 10 } },
		expectation{ placement_layout::reversed, { 3, 5 } },
		expectation{ placement_layout::alternating, { 3, 5 } },
		expectation{ placement_layout::offset, { 2, 3, 5 } },
		expectation{ placement_layout::transposed, { 5, 3 } },
		expectation{ placement_layout::broadcast, { 1, 5 } }
	);
	const auto placement = make_placement(std::get<0>(test));

	CHECK( placement.get_base_extents(make_span(extents)) == std::get<1>(test) );
}

TEST_CASE(
	"get_value_extents should give the extents of a view but for a "
	"broadcast one",
	"[operand_placement][cpu]"
)
{
	const std::vector<std::size_t> extents = { 1, 4, 5 };

	CHECK(
		make_placement(placement_layout::strided)
			.get_value_extents(make_span(extents)) == extents
	);
	CHECK(
		make_placement(placement_layout::broadcast)
			.get_value_extents(make_span(extents)) ==
		std::vector<std::size_t>{ 1, 1, 5 }
	);
}

TEST_CASE(
	"make_view should lay a view out in its base",
	"[operand_placement][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const std::vector<std::size_t> extents = { 3, 5 };
	using expectation = std::tuple<
		placement_layout,
		std::vector<std::ptrdiff_t>,
		std::ptrdiff_t
	>;
	const auto test = GENERATE(
		expectation{ placement_layout::contiguous, { 5, 1 }, 0 },
		expectation{ placement_layout::strided, { 20, 2 }, 0 },
		expectation{ placement_layout::reversed, { -5, -1 }, 14 },
		expectation{ placement_layout::alternating, { 5, -1 }, 4 },
		expectation{ placement_layout::offset, { 5, 1 }, 15 },
		expectation{ placement_layout::transposed, { 1, 3 }, 0 },
		expectation{ placement_layout::broadcast, { 0, 1 }, 0 }
	);
	const auto placement = make_placement(std::get<0>(test));
	auto base = empty(
		make_contiguous_array_descriptor(
			make_span(placement.get_base_extents(make_span(extents))),
			numerical_type::int32
		),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);

	const auto view = placement.make_view(base, make_span(extents));

	const auto &layout = view.get_descriptor().get_layout();
	CHECK( get_extents(layout) == extents );
	CHECK( get_strides(layout) == std::get<1>(test) );
	CHECK( layout.get_offset() == std::get<2>(test) );
}

TEST_CASE(
	"make_view should view an empty base reversed",
	"[operand_placement][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const std::vector<std::size_t> extents = { 0, 4 };
	const auto placement = make_placement(placement_layout::reversed);
	auto base = empty(
		make_contiguous_array_descriptor(
			make_span(extents),
			numerical_type::int32
		),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);

	const auto view = placement.make_view(base, make_span(extents));

	CHECK( get_extents(view.get_descriptor().get_layout()) == extents );
}

TEST_CASE(
	"make_view should view a scalar at an offset",
	"[operand_placement][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const std::vector<std::size_t> extents;
	const auto placement = make_placement(placement_layout::offset);
	auto base = empty(
		make_contiguous_array_descriptor(
			make_span(placement.get_base_extents(make_span(extents))),
			numerical_type::int32
		),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);

	const auto view = placement.make_view(base, make_span(extents));

	const auto &layout = view.get_descriptor().get_layout();
	CHECK( layout.get_rank() == 0 );
	CHECK( layout.get_offset() == 1 );
}

TEST_CASE(
	"make_value_view should write a broadcast view through its whole base",
	"[operand_placement][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const std::vector<std::size_t> extents = { 3, 5 };
	const auto placement = make_placement(placement_layout::broadcast);
	auto base = empty(
		make_contiguous_array_descriptor(
			make_span(placement.get_base_extents(make_span(extents))),
			numerical_type::int32
		),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);

	const auto values = placement.make_value_view(base, make_span(extents));

	CHECK(
		get_extents(values.get_descriptor().get_layout()) ==
		std::vector<std::size_t>{ 1, 5 }
	);
}
