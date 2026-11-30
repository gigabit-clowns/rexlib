// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/strides/operand_pointers.hpp>

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include <array>
#include <cstddef>
#include <tuple>
#include <utility>

using namespace rexlib::cpu;

TEST_CASE(
	"offset_pointers should displace every pointer by its own offset",
	"[operand_pointers]"
)
{
	std::array<float, 8> output{};
	const std::array<int, 8> input{};
	const std::array<std::ptrdiff_t, 2> offsets = {{ 3, 5 }};

	const auto result = detail::offset_pointers(
		std::make_tuple(output.data(), input.data()),
		offsets.data(),
		std::index_sequence_for<float*, const int*>()
	);

	CHECK( std::get<0>(result) == output.data() + 3 );
	CHECK( std::get<1>(result) == input.data() + 5 );
}

TEST_CASE(
	"step_pointers should step every pointer by its resolved stride",
	"[operand_pointers]"
)
{
	std::array<float, 16> output{};
	const std::array<int, 16> left{};
	const std::array<int, 16> right{};
	const auto pointers =
		std::make_tuple(output.data(), left.data(), right.data());

	// A contiguous operand, a broadcast one and one stepping by three.
	const auto result = detail::step_pointers(
		pointers,
		4,
		std::make_tuple(
			contiguous_stride_tag(),
			broadcasting_stride_tag(),
			std::ptrdiff_t(3)
		),
		std::make_index_sequence<3>()
	);

	CHECK( std::get<0>(result) == output.data() + 4 );
	CHECK( std::get<1>(result) == left.data() );
	CHECK( std::get<2>(result) == right.data() + 12 );
}

TEST_CASE(
	"step_pointers should step every pointer by its run time stride",
	"[operand_pointers]"
)
{
	std::array<float, 16> output{};
	const std::array<int, 16> input{};
	const std::array<std::ptrdiff_t, 2> strides = {{ 2, -1 }};

	const auto result = detail::step_pointers(
		std::make_tuple(output.data(), input.data() + 8),
		3,
		strides,
		std::make_index_sequence<2>()
	);

	CHECK( std::get<0>(result) == output.data() + 6 );
	CHECK( std::get<1>(result) == input.data() + 5 );
}
