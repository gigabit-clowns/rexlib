// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/layout/counter_layout.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

std::vector<std::ptrdiff_t> strides_of(const strided_layout &layout)
{
	std::vector<std::ptrdiff_t> strides;
	layout.get_strides(strides);
	return strides;
}

std::vector<std::size_t> extents_of(const strided_layout &layout)
{
	std::vector<std::size_t> extents;
	layout.get_extents(extents);
	return extents;
}

} // anonymous namespace

TEST_CASE(
	"make_counter_layout counts every axis in row-major order",
	"[counter_layout]"
)
{
	const std::vector<std::size_t> extents = { 2, 3, 4 };

	const auto counter = make_counter_layout(make_span(extents));

	CHECK( extents_of(counter) == extents );
	CHECK( strides_of(counter) == std::vector<std::ptrdiff_t>{ 12, 4, 1 } );
	CHECK( counter.get_offset() == 0 );
	CHECK(
		make_counter_layout(span<const std::size_t>()).get_rank() == 0
	);
}

TEST_CASE(
	"make_counter_layout counts only the axes it is given",
	"[counter_layout]"
)
{
	const std::vector<std::size_t> extents = { 2, 3, 4, 5 };
	const std::vector<std::size_t> counted = { 0, 2, 3 };
	const std::vector<std::size_t> every = { 0, 1, 2, 3 };
	const std::vector<std::size_t> one = { 1 };

	const auto counter =
		make_counter_layout(make_span(extents), make_span(counted));

	CHECK( extents_of(counter) == extents );
	CHECK( strides_of(counter) == std::vector<std::ptrdiff_t>{ 20, 0, 5, 1 } );
	CHECK( counter.get_offset() == 0 );
	CHECK(
		strides_of(make_counter_layout(make_span(extents), make_span(every)))
		== strides_of(make_counter_layout(make_span(extents)))
	);
	CHECK(
		strides_of(make_counter_layout(make_span(extents), make_span(one)))
		== std::vector<std::ptrdiff_t>{ 0, 1, 0, 0 }
	);
	CHECK(
		strides_of(
			make_counter_layout(
				make_span(extents),
				span<const std::size_t>()
			)
		) == std::vector<std::ptrdiff_t>{ 0, 0, 0, 0 }
	);
}

TEST_CASE(
	"make_counter_layout rejects counted axes beyond the rank",
	"[counter_layout]"
)
{
	const std::vector<std::size_t> extents = { 2, 3 };
	const std::vector<std::size_t> counted = { 0, 2 };

	CHECK_THROWS_AS(
		make_counter_layout(make_span(extents), make_span(counted)),
		std::out_of_range
	);
}

TEST_CASE(
	"make_counter_layout rejects counted axes out of order or repeated",
	"[counter_layout]"
)
{
	const std::vector<std::size_t> extents = { 2, 3, 4 };
	const std::vector<std::size_t> descending = { 2, 0 };
	const std::vector<std::size_t> repeated = { 1, 1 };

	CHECK_THROWS_AS(
		make_counter_layout(make_span(extents), make_span(descending)),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		make_counter_layout(make_span(extents), make_span(repeated)),
		std::invalid_argument
	);
}
