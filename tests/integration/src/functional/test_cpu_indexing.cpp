// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/functional/indexing.hpp>

#include "fixtures/reduction_verb_fixture.hpp"

#include <rexlib/functional/reduction.hpp>

#include <array>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using rexlib::test::element_value;
using rexlib::test::reduction_verb_fixture;

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis takes the elements at the indices of each line",
	"[array_indexing][cpu]"
)
{
	const auto operand = make_sequence_operand<float32_t>(
		{ 2, 4 },
		{ 10, 11, 12, 13, 20, 21, 22, 23 }
	);
	const auto indices = make_sequence_operand<std::int64_t>(
		{ 2, 3 },
		{ 3, 0, 0, 1, 2, 1 }
	);

	check_values<float32_t>(
		rexlib::take_along_axis(operand, indices, 1, context),
		{ 2, 3 },
		{ 13, 10, 10, 21, 22, 21 }
	);
	check_values<float32_t>(
		rexlib::take_along_axis(operand, indices, -1, context),
		{ 2, 3 },
		{ 13, 10, 10, 21, 22, 21 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis counts an index below zero from the end",
	"[array_indexing][cpu]"
)
{
	const auto operand =
		make_sequence_operand<float32_t>({ 4 }, { 10, 11, 12, 13 });
	const auto indices =
		make_sequence_operand<std::int64_t>({ 4 }, { -1, -2, -3, -4 });

	check_values<float32_t>(
		rexlib::take_along_axis(operand, indices, 0, context),
		{ 4 },
		{ 13, 12, 11, 10 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis takes the nearest end for an index outside the axis",
	"[array_indexing][cpu]"
)
{
	const auto operand =
		make_sequence_operand<float32_t>({ 4 }, { 10, 11, 12, 13 });
	const auto indices = make_sequence_operand<std::int64_t>(
		{ 6 },
		{ 4, 5, 1000, -5, -6, -1000 }
	);

	check_values<float32_t>(
		rexlib::take_along_axis(operand, indices, 0, context),
		{ 6 },
		{ 13, 13, 13, 10, 10, 10 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis takes along an axis that is not the last",
	"[array_indexing][cpu]"
)
{
	// Three rows of two columns; the indices select a row for each column.
	const auto operand = make_sequence_operand<float32_t>(
		{ 3, 2 },
		{ 10, 11, 20, 21, 30, 31 }
	);
	const auto indices = make_sequence_operand<std::int64_t>(
		{ 4, 2 },
		{ 2, 0, 0, 0, 1, 2, -1, 1 }
	);

	check_values<float32_t>(
		rexlib::take_along_axis(operand, indices, 0, context),
		{ 4, 2 },
		{ 30, 11, 10, 11, 20, 31, 30, 21 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis broadcasts the other axes of its operands",
	"[array_indexing][cpu]"
)
{
	const auto table = make_sequence_operand<float32_t>(
		{ 2, 3 },
		{ 10, 11, 12, 20, 21, 22 }
	);
	const auto line = make_sequence_operand<float32_t>({ 3 }, { 10, 11, 12 });
	const auto index_line =
		make_sequence_operand<std::int64_t>({ 2 }, { 2, 0 });
	const auto index_table = make_sequence_operand<std::int64_t>(
		{ 2, 2 },
		{ 2, 0, 1, 1 }
	);

	SECTION( "one line of indices takes from every line of values" )
	{
		check_values<float32_t>(
			rexlib::take_along_axis(table, index_line, -1, context),
			{ 2, 2 },
			{ 12, 10, 22, 20 }
		);
	}

	SECTION( "every line of indices takes from the one line of values" )
	{
		check_values<float32_t>(
			rexlib::take_along_axis(line, index_table, -1, context),
			{ 2, 2 },
			{ 12, 10, 11, 11 }
		);
	}

	SECTION( "an axis of extent one broadcasts on either operand" )
	{
		// Two columns of three values against indices of one column.
		const auto columns = make_sequence_operand<float32_t>(
			{ 3, 2 },
			{ 10, 20, 11, 21, 12, 22 }
		);
		const auto index_column =
			make_sequence_operand<std::int64_t>({ 2, 1 }, { 2, 0 });

		check_values<float32_t>(
			rexlib::take_along_axis(columns, index_column, 0, context),
			{ 2, 2 },
			{ 12, 22, 10, 20 }
		);
	}
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis keeps the type of its value",
	"[array_indexing][cpu]"
)
{
	const auto indices =
		make_sequence_operand<std::int64_t>({ 3 }, { 1, 1, 0 });
	const auto check = [this, &indices] (auto zero)
	{
		using element_type = decltype(zero);
		const auto operand = make_sequence_operand<element_type>(
			{ 2 },
			{ element_value(0, 1), element_value(1, 0) }
		);

		check_values<element_type>(
			rexlib::take_along_axis(operand, indices, 0, context),
			{ 3 },
			{ element_value(1, 0), element_value(1, 0), element_value(0, 1) }
		);
	};

	check(bool());
	check(std::uint8_t());
	check(std::int64_t());
	check(float16_t());
	check(float64_t());
	check(std::complex<float>());
	check(std::complex<double>());
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis at the indices of argmax gives amax",
	"[array_indexing][cpu]"
)
{
	const std::vector<std::size_t> extents = { 2, 3, 2 };
	const auto operand = make_sequence_operand<float32_t>(
		extents,
		{ 4, 9, 7, 1, 5, 8, 3, 3, 6, 2, 0, 5 }
	);
	const auto axis = GENERATE(0, 1, 2);
	const std::array<std::ptrdiff_t, 1> axes = {{ axis }};

	const auto positions =
		rexlib::argmax(operand, make_span(axes), true, context);
	const auto taken =
		rexlib::take_along_axis(operand, positions, axis, context);
	const auto largest = rexlib::amax(operand, make_span(axes), true, context);

	CHECK( taken.get_descriptor() == largest.get_descriptor() );
	const std::size_t count = 12 / extents[static_cast<std::size_t>(axis)];
	CHECK(
		read_host<float32_t>(taken, count) ==
		read_host<float32_t>(largest, count)
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis of a transposed view follows its axes",
	"[array_indexing][cpu]"
)
{
	auto operand = make_sequence_operand<float32_t>(
		{ 2, 3 },
		{ 10, 11, 12, 20, 21, 22 }
	);
	const array transposed(
		operand.share_storage(),
		array_descriptor(
			operand.get_descriptor().get_layout().transpose(),
			operand.get_descriptor().get_data_type()
		)
	);
	const auto indices = make_sequence_operand<std::int64_t>(
		{ 3, 2 },
		{ 1, 0, 0, 0, 1, 1 }
	);

	// The view has three rows of two elements: 10 20, 11 21 and 12 22.
	check_values<float32_t>(
		rexlib::take_along_axis(transposed, indices, 1, context),
		{ 3, 2 },
		{ 20, 10, 11, 11, 22, 22 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis writes into the output it is given",
	"[array_indexing][cpu]"
)
{
	const auto operand =
		make_sequence_operand<float32_t>({ 3 }, { 10, 11, 12 });
	const auto indices =
		make_sequence_operand<std::int64_t>({ 2 }, { 2, 1 });
	auto out = make_sequence_operand<float32_t>({ 2 }, { 0, 0 });

	rexlib::take_along_axis(operand, indices, 0, context, &out);

	check_values<float32_t>(out, { 2 }, { 12, 11 });
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis of no index has no element",
	"[array_indexing][cpu]"
)
{
	const auto operand = make_sequence_operand<float32_t>(
		{ 2, 3 },
		{ 10, 11, 12, 20, 21, 22 }
	);
	const auto indices = make_sequence_operand<std::int64_t>({ 2, 0 }, {});

	check_values<float32_t>(
		rexlib::take_along_axis(operand, indices, 1, context),
		{ 2, 0 },
		{}
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis rejects a value without elements along the axis",
	"[array_indexing][cpu]"
)
{
	const auto operand = make_sequence_operand<float32_t>({ 2, 0 }, {});
	const auto indices =
		make_sequence_operand<std::int64_t>({ 2, 1 }, { 0, 0 });
	const auto none = make_sequence_operand<std::int64_t>({ 2, 0 }, {});

	CHECK_THROWS_AS(
		rexlib::take_along_axis(operand, indices, 1, context),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		rexlib::take_along_axis(operand, none, 1, context),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis rejects indices that are not int64",
	"[array_indexing][cpu]"
)
{
	const auto operand =
		make_sequence_operand<float32_t>({ 3 }, { 10, 11, 12 });
	const auto narrow = make_sequence_operand<std::int32_t>({ 2 }, { 2, 1 });
	const auto real = make_sequence_operand<float32_t>({ 2 }, { 2, 1 });

	CHECK_THROWS_AS(
		rexlib::take_along_axis(operand, narrow, 0, context),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		rexlib::take_along_axis(operand, real, 0, context),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis rejects an axis its operands do not have and operands "
	"that do not broadcast",
	"[array_indexing][cpu]"
)
{
	const auto operand = make_sequence_operand<float32_t>(
		{ 2, 3 },
		{ 10, 11, 12, 20, 21, 22 }
	);
	const auto indices = make_sequence_operand<std::int64_t>(
		{ 3, 1 },
		{ 0, 0, 0 }
	);
	const auto line = make_sequence_operand<std::int64_t>({ 2 }, { 0, 0 });

	CHECK_THROWS_AS(
		rexlib::take_along_axis(operand, indices, 2, context),
		std::out_of_range
	);
	CHECK_THROWS_AS(
		rexlib::take_along_axis(operand, indices, 1, context),
		std::invalid_argument
	);
	// The line of indices has no axis 0 of the two the value has.
	CHECK_THROWS_AS(
		rexlib::take_along_axis(operand, line, 0, context),
		std::invalid_argument
	);
}
