// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/accumulator_buffers.hpp>

#include <rexlib/core/meta/type_list.hpp>

#include <cstddef>
#include <memory>
#include <tuple>
#include <type_traits>

using namespace rexlib;
using namespace rexlib::cpu::detail;

TEST_CASE(
	"accumulator_buffers should hold one array per accumulator type",
	"[accumulator_buffers]"
)
{
	STATIC_CHECK(
		std::is_same<
			accumulator_buffers<type_list<double, bool, double>>::type,
			std::tuple<
				std::unique_ptr<double[]>,
				std::unique_ptr<bool[]>,
				std::unique_ptr<double[]>
			>
		>::value
	);
}

TEST_CASE(
	"allocate_accumulator_buffers should give every buffer value-initialized "
	"accumulators",
	"[accumulator_buffers]"
)
{
	accumulator_buffers<type_list<int, bool>>::type buffers;

	allocate_accumulator_buffers(buffers, 3);

	REQUIRE( std::get<0>(buffers) );
	REQUIRE( std::get<1>(buffers) );
	for (std::size_t i = 0; i < 3; ++i)
	{
		CHECK( std::get<0>(buffers)[i] == 0 );
		CHECK_FALSE( std::get<1>(buffers)[i] );
	}
}
