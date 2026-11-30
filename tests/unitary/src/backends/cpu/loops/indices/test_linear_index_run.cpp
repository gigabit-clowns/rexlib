// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/indices/linear_index_run.hpp>

#include <array>
#include <cstddef>

using namespace rexlib::cpu;

TEST_CASE(
	"linear_index_run should hold the index it is constructed at",
	"[linear_index_run]"
)
{
	const linear_index_run<std::ptrdiff_t> run(10, 3);

	CHECK( run.get_index() == 10 );
}

TEST_CASE(
	"linear_index_run should advance by its stride for every element",
	"[linear_index_run]"
)
{
	const linear_index_run<std::ptrdiff_t> run(10, 3);

	CHECK( run.advanced(0).get_index() == 10 );
	CHECK( run.advanced(1).get_index() == 13 );
	CHECK( run.advanced(4).get_index() == 22 );
}

TEST_CASE(
	"linear_index_run should be placed at the offset a cursor gives its "
	"operand",
	"[linear_index_run]"
)
{
	const linear_index_run<std::ptrdiff_t> run(0, 2);
	const std::array<std::ptrdiff_t, 1> offsets = {{ 40 }};

	const auto placed = run.rebased(offsets.data());

	CHECK( placed.get_index() == 40 );
	CHECK( placed.advanced(1).get_index() == 42 );
}
