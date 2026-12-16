// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <em/skeletons/central_slice/slice_insertion_offsets.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/slice_insertion_layout_plan.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace rexlib;
using namespace rexlib::cuda;

namespace
{

operand_descriptor make_descriptor(std::vector<std::size_t> extents)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		numerical_type::float32,
		nullptr
	);
}

/**
 * @brief The row of a group, as a vector.
 */
std::vector<std::int64_t> get_row(
	const slice_insertion_offsets &offsets,
	insertion_group group,
	std::size_t row
)
{
	const auto values = offsets.get_values();
	const auto width = offsets.get_width(group);
	const auto start = offsets.get_start(group) + row * width;
	return std::vector<std::int64_t>(
		values.begin() + static_cast<std::ptrdiff_t>(start),
		values.begin() + static_cast<std::ptrdiff_t>(start + width)
	);
}

} // anonymous namespace

TEST_CASE(
	"slice_insertion_offsets should hold the offsets of every operand at "
	"every element of each group, outputs in the kept rows",
	"[slice_insertion_offsets]"
)
{
	// Two pairs of accumulators, three slices each, sharing the transforms.
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 2, 1, 8, 8, 5 }), make_descriptor({ 2, 1, 8, 8, 5 })
	};
	const std::array<operand_descriptor, 5> inputs = {
		make_descriptor({ 2, 1, 8, 8, 5 }),
		make_descriptor({ 2, 1, 8, 8, 5 }),
		make_descriptor({ 2, 3, 4, 3 }),
		make_descriptor({ 3, 3, 4 }),
		make_descriptor({ 3 })
	};
	const std::array<std::size_t, 5> ranks = {{ 3, 3, 2, 2, 1 }};
	const slice_insertion_layout_plan plan(
		make_span(outputs),
		make_span(inputs),
		make_span(ranks),
		3,
		span<const std::size_t>()
	);

	const slice_insertion_offsets offsets(plan, 5, 2);

	CHECK( offsets.get_count(insertion_group::kept) == 2 );
	CHECK( offsets.get_count(insertion_group::slice) == 3 );
	CHECK( offsets.get_count(insertion_group::image) == 1 );
	CHECK( offsets.get_count(insertion_group::shift) == 1 );
	CHECK( offsets.get_width(insertion_group::kept) == 7 );
	CHECK( offsets.get_width(insertion_group::slice) == 5 );
	CHECK( offsets.get_values().size() == 2 * 7 + 3 * 5 + 5 + 5 );

	CHECK(
		get_row(offsets, insertion_group::kept, 1) ==
		std::vector<std::int64_t>({ 320, 320, 36, 0, 0, 320, 320 })
	);
	CHECK(
		get_row(offsets, insertion_group::slice, 2) ==
		std::vector<std::int64_t>({ 0, 0, 24, 24, 0 })
	);
	CHECK(
		get_row(offsets, insertion_group::image, 0) ==
		std::vector<std::int64_t>({ 0, 0, 0, 0, 0 })
	);
}

TEST_CASE(
	"slice_insertion_offsets should hold no row for an empty group",
	"[slice_insertion_offsets]"
)
{
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 8, 8, 5 }), make_descriptor({ 8, 8, 5 })
	};
	const std::array<operand_descriptor, 5> inputs = {
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 8, 8, 5 }),
		make_descriptor({ 0, 4, 3 }),
		make_descriptor({ 0, 3, 4 }),
		make_descriptor({ 3 })
	};
	const std::array<std::size_t, 5> ranks = {{ 3, 3, 2, 2, 1 }};
	const slice_insertion_layout_plan plan(
		make_span(outputs),
		make_span(inputs),
		make_span(ranks),
		3,
		span<const std::size_t>()
	);

	const slice_insertion_offsets offsets(plan, 5, 2);

	CHECK( offsets.get_count(insertion_group::slice) == 0 );
	CHECK( offsets.get_start(insertion_group::image) ==
		offsets.get_start(insertion_group::slice) );
}
