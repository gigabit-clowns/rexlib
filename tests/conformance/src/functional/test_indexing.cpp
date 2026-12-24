// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/functional/indexing.hpp>

#include "../fixtures/reduction_verb_fixture.hpp"

#include <rexlib/functional/reduction.hpp>

#include <array>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <vector>

using namespace rexlib;
using rexlib::test::element_value;
using rexlib::test::reduction_verb_fixture;

namespace
{

using shape_type = std::vector<std::size_t>;

bool add_elements(bool x, bool y)
{
	return x || y;
}

float16_t add_elements(float16_t x, float16_t y)
{
	return float16_t(static_cast<float>(x) + static_cast<float>(y));
}

template <typename T>
typename std::enable_if<std::is_floating_point<T>::value, T>::type
add_elements(T x, T y)
{
	return x + y;
}

template <typename T>
typename std::enable_if<std::is_integral<T>::value, T>::type
add_elements(T x, T y)
{
	return static_cast<T>(
		static_cast<std::uint64_t>(x) + static_cast<std::uint64_t>(y)
	);
}

template <typename T>
std::complex<T> add_elements(
	const std::complex<T> &x,
	const std::complex<T> &y
)
{
	return std::complex<T>(
		add_elements(x.real(), y.real()),
		add_elements(x.imag(), y.imag())
	);
}

// The sums of operands of three axes given in the order of their indices,
// one element at a time.
template <typename T>
std::vector<T> add_serially(
	const shape_type &shape,
	std::vector<T> result,
	const shape_type &value_shape,
	const std::vector<std::int64_t> &indices,
	const std::vector<T> &values,
	std::size_t axis
)
{
	const auto extent = static_cast<std::int64_t>(shape[axis]);
	for (std::size_t i = 0; i < indices.size(); ++i)
	{
		shape_type target = {
			i / (value_shape[1] * value_shape[2]),
			(i / value_shape[2]) % value_shape[1],
			i % value_shape[2]
		};
		auto index = indices[i];
		index = index < 0 ? index + extent : index;
		index = index < 0 ? 0 : index;
		index = index >= extent ? extent - 1 : index;
		target[axis] = static_cast<std::size_t>(index);
		const auto element =
			(target[0] * shape[1] + target[1]) * shape[2] + target[2];
		const T sum = add_elements(T(result[element]), T(values[i]));
		result[element] = sum;
	}
	return result;
}

} // anonymous namespace

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis takes the elements at the indices of each line",
	"[array_indexing]"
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
	"[array_indexing]"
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
	"[array_indexing]"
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
	"[array_indexing]"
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
	"[array_indexing]"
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
	"[array_indexing]"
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
	"[array_indexing]"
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
	CHECK(
		download<float32_t>(taken) ==
		download<float32_t>(largest)
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis of a transposed view follows its axes",
	"[array_indexing]"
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
	"[array_indexing]"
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
	"[array_indexing]"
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
	"[array_indexing]"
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
	"[array_indexing]"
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
	"[array_indexing]"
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

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis adds the values at the indices of each line",
	"[array_indexing]"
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
	const auto values = make_sequence_operand<float32_t>(
		{ 2, 3 },
		{ 100, 200, 300, 400, 500, 600 }
	);
	const auto axis = GENERATE(1, -1);

	check_values<float32_t>(
		rexlib::add_along_axis(operand, indices, values, axis, context),
		{ 2, 4 },
		{ 510, 11, 12, 113, 20, 1021, 522, 23 }
	);
	check_values<float32_t>(
		operand,
		{ 2, 4 },
		{ 10, 11, 12, 13, 20, 21, 22, 23 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis counts an index below zero from the end and takes the "
	"nearest end for one outside the axis",
	"[array_indexing]"
)
{
	using limits = std::numeric_limits<std::int64_t>;
	const auto operand =
		make_sequence_operand<std::int32_t>({ 4 }, { 0, 0, 0, 0 });
	const auto indices = upload(
		make_descriptor({ 8 }, numerical_type::int64),
		std::vector<std::int64_t>{
			-1, -3, 4, 1000, limits::max(), -5, -1000, limits::min()
		}
	);
	const auto values = make_sequence_operand<std::int32_t>(
		{ 8 },
		{ 1, 2, 4, 8, 16, 32, 64, 128 }
	);

	check_values<std::int32_t>(
		rexlib::add_along_axis(operand, indices, values, 0, context),
		{ 4 },
		{ 224, 2, 0, 29 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis adds along an axis that is not the last",
	"[array_indexing]"
)
{
	// Three rows of two columns; the indices select a row for each column.
	const auto operand = make_sequence_operand<float32_t>(
		{ 3, 2 },
		{ 10, 11, 20, 21, 30, 31 }
	);
	const auto indices = make_sequence_operand<std::int64_t>(
		{ 4, 2 },
		{ 2, 0, 0, 0, 0, 2, -1, 1 }
	);
	const auto values = make_sequence_operand<float32_t>(
		{ 4, 2 },
		{ 100, 200, 300, 400, 500, 600, 700, 800 }
	);

	check_values<float32_t>(
		rexlib::add_along_axis(operand, indices, values, 0, context),
		{ 3, 2 },
		{ 810, 611, 20, 821, 830, 631 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis broadcasts the other axes of its operands",
	"[array_indexing]"
)
{
	const auto line = make_sequence_operand<float32_t>({ 3 }, { 10, 11, 12 });
	const auto table = make_sequence_operand<float32_t>(
		{ 2, 3 },
		{ 10, 11, 12, 20, 21, 22 }
	);
	const auto index_line =
		make_sequence_operand<std::int64_t>({ 2 }, { 2, 2 });
	const auto index_table = make_sequence_operand<std::int64_t>(
		{ 2, 2 },
		{ 2, 0, 1, 1 }
	);
	const auto value_line =
		make_sequence_operand<float32_t>({ 2 }, { 100, 200 });
	const auto value_table = make_sequence_operand<float32_t>(
		{ 2, 2 },
		{ 100, 200, 300, 400 }
	);

	SECTION( "one line of indices serves every line of values" )
	{
		check_values<float32_t>(
			rexlib::add_along_axis(
				table, index_line, value_table, -1, context
			),
			{ 2, 3 },
			{ 10, 11, 312, 20, 21, 722 }
		);
	}

	SECTION( "one line of values goes to several lines of indices" )
	{
		check_values<float32_t>(
			rexlib::add_along_axis(
				table, index_table, value_line, -1, context
			),
			{ 2, 3 },
			{ 210, 11, 112, 20, 321, 22 }
		);
	}

	SECTION( "every line of values has a copy of the one line to add into" )
	{
		check_values<float32_t>(
			rexlib::add_along_axis(
				line, index_table, value_table, -1, context
			),
			{ 2, 3 },
			{ 210, 11, 112, 10, 711, 12 }
		);
	}

	SECTION( "one index names the row of every column" )
	{
		// Three rows of two values into two rows.
		const auto rows =
			make_sequence_operand<float32_t>({ 2, 2 }, { 1, 2, 3, 4 });
		const auto row_indices =
			make_sequence_operand<std::int64_t>({ 3, 1 }, { 1, 0, 1 });
		const auto row_values = make_sequence_operand<float32_t>(
			{ 3, 2 },
			{ 10, 20, 30, 40, 50, 60 }
		);

		check_values<float32_t>(
			rexlib::add_along_axis(
				rows, row_indices, row_values, 0, context
			),
			{ 2, 2 },
			{ 31, 42, 63, 84 }
		);
	}
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis adds the values of an index in the order they have "
	"along the axis",
	"[array_indexing]"
)
{
	// Beside 2^24 a one is lost, so each order has a sum of its own.
	const auto operand = make_sequence_operand<float32_t>({ 2 }, { 0, 0 });
	const auto indices = make_sequence_operand<std::int64_t>(
		{ 6 },
		{ 0, 1, 0, 1, 0, 1 }
	);
	const auto values = make_sequence_operand<float32_t>(
		{ 6 },
		{ 16777216, 16777216, 1, -16777216, -16777216, 1 }
	);

	check_values<float32_t>(
		rexlib::add_along_axis(operand, indices, values, 0, context),
		{ 2 },
		{ 0, 1 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis rounds to the type of the array after every value",
	"[array_indexing]"
)
{
	// Half precision holds 2048 and 2050 and nothing in between.
	const auto operand = make_sequence_operand<float16_t>({ 1 }, { 2048 });
	const auto indices =
		make_sequence_operand<std::int64_t>({ 4 }, { 0, 0, 0, 0 });
	const auto values =
		make_sequence_operand<float16_t>({ 4 }, { 1, 1, 1, 1 });

	check_values<float16_t>(
		rexlib::add_along_axis(operand, indices, values, 0, context),
		{ 1 },
		{ 2048 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis wraps integers and adds booleans as a disjunction",
	"[array_indexing]"
)
{
	using limits = std::numeric_limits<std::int64_t>;
	const auto indices =
		make_sequence_operand<std::int64_t>({ 3 }, { 0, 1, 0 });

	check_values<std::uint8_t>(
		rexlib::add_along_axis(
			make_sequence_operand<std::uint8_t>({ 2 }, { 250, 1 }),
			indices,
			make_sequence_operand<std::uint8_t>({ 3 }, { 3, 1, 4 }),
			0,
			context
		),
		{ 2 },
		{ 1, 2 }
	);

	const auto wide = make_descriptor({ 1 }, numerical_type::int64);
	const auto wrapped = rexlib::add_along_axis(
		upload(wide, std::vector<std::int64_t>{ limits::max() }),
		upload(wide, std::vector<std::int64_t>{ 0 }),
		upload(wide, std::vector<std::int64_t>{ 1 }),
		0,
		context
	);
	CHECK(
		download<std::int64_t>(wrapped) ==
		std::vector<std::int64_t>{ limits::min() }
	);

	check_values<bool>(
		rexlib::add_along_axis(
			make_sequence_operand<bool>({ 3 }, { 0, 0, 1 }),
			indices,
			make_sequence_operand<bool>({ 3 }, { 1, 0, 1 }),
			0,
			context
		),
		{ 3 },
		{ 1, 0, 1 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis adds elements of every type in every layout",
	"[array_indexing]"
)
{
	const auto axis = GENERATE(0, 1, 2);
	const auto layout = GENERATE(
		operand_layout::contiguous,
		operand_layout::strided,
		operand_layout::reversed,
		operand_layout::offset,
		operand_layout::transposed
	);
	// Whether the layout is that of the array, the indices, the values or
	// all of them.
	const auto operand = GENERATE(0, 1, 2, 3);
	INFO( "axis " << axis << ", " << layout << " operand " << operand );
	const auto layout_of = [layout, operand] (int asked)
	{
		return operand == asked || operand == 3 ?
			layout :
			operand_layout::contiguous;
	};

	const shape_type shape = { 3, 4, 5 };
	auto value_shape = shape;
	value_shape[static_cast<std::size_t>(axis)] = 7;
	const auto value_count = rexlib::detail::count_elements(value_shape);
	std::vector<std::int64_t> indices(value_count);
	for (std::size_t i = 0; i < value_count; ++i)
	{
		indices[i] = static_cast<std::int64_t>((i * 11) % 13) - 6;
	}
	const auto placed_indices = upload_as(
		value_shape, layout_of(1), indices, std::int64_t(99)
	);

	sweep(
		rexlib::test::all_numerical_types(),
		[&] (numerical_type type)
		{
			dispatch_numerical_types(
				[&] (auto tag)
				{
					using element_type = typename decltype(tag)::type;
					const auto x = rexlib::test::spread_values<element_type>(
						{ { 0, 1 }, { 3, 0 }, { 1, 7 }, { 0, 0 }, { 5, 2 } },
						60
					);
					const auto values =
						rexlib::test::spread_values<element_type>(
							{ { 1, 2 }, { 0, 0 }, { 6, 1 } },
							value_count
						);
					const auto guard = element_value(9, 9).as<element_type>();
					const auto expected = add_serially<element_type>(
						shape,
						x,
						value_shape,
						indices,
						values,
						static_cast<std::size_t>(axis)
					);
					const auto placed_x =
						this->upload_as(shape, layout_of(0), x, guard);
					const auto placed_values = this->upload_as(
						value_shape, layout_of(2), values, guard
					);
					auto out = guarded_output::make(
						this->context, shape, guard
					);

					const auto result = rexlib::add_along_axis(
						placed_x,
						placed_indices,
						placed_values,
						axis,
						this->context
					);
					rexlib::add_along_axis(
						placed_x,
						placed_indices,
						placed_values,
						axis,
						this->context,
						&out.get_view()
					);

					CHECK(
						result.get_descriptor().get_data_type() ==
						numerical_type_of<element_type>::value
					);
					CHECK(
						this->template download<element_type>(result) ==
						expected
					);
					CHECK(
						this->template download<element_type>(
							out.get_view()
						) == expected
					);
					out.check_guard(this->context, guard);
				},
				type
			);
		}
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis updates the array it is given as the output in place",
	"[array_indexing]"
)
{
	const auto axis = GENERATE(0, 1, 2);
	const auto layout = GENERATE(
		operand_layout::contiguous,
		operand_layout::strided,
		operand_layout::reversed,
		operand_layout::transposed
	);
	INFO( "axis " << axis << ", " << layout );
	const shape_type shape = { 3, 4, 5 };
	auto value_shape = shape;
	value_shape[static_cast<std::size_t>(axis)] = 7;
	const auto value_count = rexlib::detail::count_elements(value_shape);
	std::vector<float32_t> x(60);
	for (std::size_t i = 0; i < x.size(); ++i)
	{
		x[i] = static_cast<float32_t>(i);
	}
	std::vector<std::int64_t> indices(value_count);
	std::vector<float32_t> values(value_count);
	for (std::size_t i = 0; i < value_count; ++i)
	{
		indices[i] = static_cast<std::int64_t>((i * 11) % 13) - 6;
		values[i] = 100.0F * static_cast<float32_t>(i + 1);
	}
	const auto placed_indices = upload(
		make_descriptor(value_shape, numerical_type::int64), indices
	);
	const auto placed_values = upload(make_descriptor(value_shape), values);
	auto placed_x = upload_as(shape, layout, x, -1.0F);

	const auto result = rexlib::add_along_axis(
		placed_x, placed_indices, placed_values, axis, context, &placed_x
	);
	rexlib::add_along_axis(
		placed_x, placed_indices, placed_values, axis, context, &placed_x
	);

	const auto unsigned_axis = static_cast<std::size_t>(axis);
	const auto once = add_serially(
		shape, x, value_shape, indices, values, unsigned_axis
	);
	CHECK( result.get_storage() == placed_x.get_storage() );
	CHECK(
		download<float32_t>(placed_x) == add_serially(
			shape, once, value_shape, indices, values, unsigned_axis
		)
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis of no index gives the array",
	"[array_indexing]"
)
{
	const auto operand = make_sequence_operand<float32_t>(
		{ 2, 3 },
		{ 10, 11, 12, 20, 21, 22 }
	);
	const auto axis = GENERATE(0, 1);
	shape_type none = { 2, 3 };
	none[static_cast<std::size_t>(axis)] = 0;

	check_values<float32_t>(
		rexlib::add_along_axis(
			operand,
			make_sequence_operand<std::int64_t>(none, {}),
			make_sequence_operand<float32_t>(none, {}),
			axis,
			context
		),
		{ 2, 3 },
		{ 10, 11, 12, 20, 21, 22 }
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis of no line has no element",
	"[array_indexing]"
)
{
	check_values<float32_t>(
		rexlib::add_along_axis(
			make_sequence_operand<float32_t>({ 0, 3 }, {}),
			make_sequence_operand<std::int64_t>({ 2 }, { 0, 1 }),
			make_sequence_operand<float32_t>({ 2 }, { 1, 2 }),
			1,
			context
		),
		{ 0, 3 },
		{}
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis rejects an array without elements along the axis",
	"[array_indexing]"
)
{
	const auto operand = make_sequence_operand<float32_t>({ 2, 0 }, {});

	CHECK_THROWS_AS(
		rexlib::add_along_axis(
			operand,
			make_sequence_operand<std::int64_t>({ 2, 1 }, { 0, 0 }),
			make_sequence_operand<float32_t>({ 2, 1 }, { 0, 0 }),
			1,
			context
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		rexlib::add_along_axis(
			operand,
			make_sequence_operand<std::int64_t>({ 2, 0 }, {}),
			make_sequence_operand<float32_t>({ 2, 0 }, {}),
			1,
			context
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis rejects indices that are not int64 and values of "
	"another type than the array",
	"[array_indexing]"
)
{
	const auto operand =
		make_sequence_operand<float32_t>({ 3 }, { 10, 11, 12 });
	const auto indices = make_sequence_operand<std::int64_t>({ 2 }, { 2, 1 });
	const auto narrow = make_sequence_operand<std::int32_t>({ 2 }, { 2, 1 });
	const auto values = make_sequence_operand<float32_t>({ 2 }, { 1, 2 });
	const auto wide_values = make_sequence_operand<float64_t>({ 2 }, { 1, 2 });

	CHECK_THROWS_AS(
		rexlib::add_along_axis(operand, narrow, values, 0, context),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		rexlib::add_along_axis(operand, indices, wide_values, 0, context),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"add_along_axis rejects an axis its operands do not have and shapes "
	"that do not go together",
	"[array_indexing]"
)
{
	const auto operand = make_sequence_operand<float32_t>(
		{ 2, 3 },
		{ 10, 11, 12, 20, 21, 22 }
	);
	const auto indices =
		make_sequence_operand<std::int64_t>({ 2 }, { 0, 0 });
	const auto values = make_sequence_operand<float32_t>({ 2 }, { 1, 2 });
	const auto one_value = make_sequence_operand<float32_t>({ 1 }, { 1 });
	const auto many_values = make_sequence_operand<float32_t>(
		{ 3, 2 },
		{ 1, 2, 3, 4, 5, 6 }
	);

	CHECK_THROWS_AS(
		rexlib::add_along_axis(operand, indices, values, 2, context),
		std::out_of_range
	);
	// The lines of indices and values have no axis 0 of the two the array
	// has.
	CHECK_THROWS_AS(
		rexlib::add_along_axis(operand, indices, values, 0, context),
		std::invalid_argument
	);
	// One value for two indices does not broadcast along the axis.
	CHECK_THROWS_AS(
		rexlib::add_along_axis(operand, indices, one_value, 1, context),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		rexlib::add_along_axis(operand, indices, many_values, 1, context),
		std::invalid_argument
	);

	// Two lines of sums do not fit in the one line they start from.
	auto line = make_sequence_operand<float32_t>({ 3 }, { 10, 11, 12 });
	const auto value_table = make_sequence_operand<float32_t>(
		{ 2, 2 },
		{ 1, 2, 3, 4 }
	);
	CHECK_THROWS_AS(
		rexlib::add_along_axis(line, indices, value_table, 1, context, &line),
		std::invalid_argument
	);
}
