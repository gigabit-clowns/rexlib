// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/functional/sorting.hpp>

#include "../fixtures/reduction_verb_fixture.hpp"

#include <rexlib/functional/indexing.hpp>
#include <rexlib/functional/reduction.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace rexlib;
using rexlib::test::element_value;
using rexlib::test::reduction_verb_fixture;
using rexlib::test::widen;

namespace
{

const double not_a_number = std::numeric_limits<double>::quiet_NaN();
const double infinite = std::numeric_limits<double>::infinity();

// Values of an array, in memory order, that every type but bool holds
// exactly. Many of them are equal.
std::vector<element_value> make_candidates(std::size_t count)
{
	std::vector<element_value> result;
	result.reserve(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		result.emplace_back(static_cast<double>((i * 37) % 23));
	}
	return result;
}

std::size_t count_elements(const std::vector<std::size_t> &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

std::vector<std::size_t> replace_extent(
	std::vector<std::size_t> extents,
	std::size_t axis,
	std::size_t extent
)
{
	extents[axis] = extent;
	return extents;
}

// Whether an element is larger than another, a not-a-number being larger
// than every number.
template <typename T>
bool is_larger(const T &x, const T &y)
{
	const auto left = widen(x);
	const auto right = widen(y);
	const auto left_is_number = left == left;
	const auto right_is_number = right == right;
	if (left_is_number && right_is_number)
	{
		return left > right;
	}
	return right_is_number;
}

// The first elements along an axis of a contiguous array of three axes and
// their positions, a line at a time with a stable sort by a comparison.
template <typename T, typename Comparison>
std::pair<std::vector<T>, std::vector<std::int64_t>> select_serially(
	const std::vector<std::size_t> &extents,
	std::size_t axis,
	std::size_t kept_count,
	const std::vector<T> &source,
	const Comparison &goes_before
)
{
	const std::vector<std::size_t> strides = {
		extents[1] * extents[2],
		extents[2],
		1
	};
	const auto kept_extents = replace_extent(extents, axis, kept_count);
	const std::vector<std::size_t> kept_strides = {
		kept_extents[1] * kept_extents[2],
		kept_extents[2],
		1
	};

	std::pair<std::vector<T>, std::vector<std::int64_t>> result;
	result.first.resize(count_elements(kept_extents));
	result.second.resize(count_elements(kept_extents));
	const auto other = (axis + 1) % 3;
	const auto another = (axis + 2) % 3;
	std::vector<std::int64_t> order(extents[axis]);
	for (std::size_t a = 0; a < extents[other]; ++a)
	{
		for (std::size_t b = 0; b < extents[another]; ++b)
		{
			const auto line = a * strides[other] + b * strides[another];
			const auto element = [&] (std::int64_t position)
			{
				return source[
					line + static_cast<std::size_t>(position) * strides[axis]
				];
			};
			std::iota(order.begin(), order.end(), std::int64_t(0));
			std::stable_sort(
				order.begin(),
				order.end(),
				[&] (std::int64_t left, std::int64_t right)
				{
					return goes_before(element(left), element(right));
				}
			);

			const auto kept_line =
				a * kept_strides[other] + b * kept_strides[another];
			for (std::size_t i = 0; i < kept_count; ++i)
			{
				const auto place = kept_line + i * kept_strides[axis];
				result.first[place] = element(order[i]);
				result.second[place] = order[i];
			}
		}
	}
	return result;
}

// The largest elements along an axis of a contiguous array of three axes
// and their positions, the smaller position first among equal ones.
template <typename T>
std::pair<std::vector<T>, std::vector<std::int64_t>> select_largest_serially(
	const std::vector<std::size_t> &extents,
	std::size_t axis,
	std::size_t kept_count,
	const std::vector<T> &source
)
{
	return select_serially(
		extents,
		axis,
		kept_count,
		source,
		[] (const T &x, const T &y) { return is_larger(x, y); }
	);
}

// The elements along an axis of a contiguous array of three axes in
// increasing order and their positions, the smaller position first among
// equal ones.
template <typename T>
std::pair<std::vector<T>, std::vector<std::int64_t>> sort_serially(
	const std::vector<std::size_t> &extents,
	std::size_t axis,
	const std::vector<T> &source
)
{
	return select_serially(
		extents,
		axis,
		extents[axis],
		source,
		[] (const T &x, const T &y) { return is_larger(y, x); }
	);
}

} // anonymous namespace

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sort and argsort give the elements of each line in increasing order "
	"and their positions",
	"[array_sorting]"
)
{
	const auto operand = make_sequence_operand<float32_t>(
		{ 2, 4 },
		{ 10, 13, 11, 12, 23, 20, 9, 21 }
	);

	SECTION( "along the last axis" )
	{
		check_values<float32_t>(
			rexlib::sort(operand, 1, context),
			{ 2, 4 },
			{ 10, 11, 12, 13, 9, 20, 21, 23 }
		);
		check_values<std::int64_t>(
			rexlib::argsort(operand, 1, context),
			{ 2, 4 },
			{ 0, 2, 3, 1, 2, 1, 3, 0 }
		);
	}

	SECTION( "along the first axis, counted from the end" )
	{
		check_values<float32_t>(
			rexlib::sort(operand, -2, context),
			{ 2, 4 },
			{ 10, 13, 9, 12, 23, 20, 11, 21 }
		);
		check_values<std::int64_t>(
			rexlib::argsort(operand, -2, context),
			{ 2, 4 },
			{ 0, 0, 1, 0, 1, 1, 0, 1 }
		);
	}
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sort and argsort arrange along each axis as a stable sort does",
	"[array_sorting]"
)
{
	// Lines longer and shorter than a device may sort at once, with
	// neighbours nearer than their own elements and farther.
	const auto extents = GENERATE(
		std::vector<std::size_t>{ 4, 5, 128 },
		std::vector<std::size_t>{ 70, 3, 11 },
		std::vector<std::size_t>{ 1, 1, 1 }
	);
	const auto count = count_elements(extents);
	const auto axis = GENERATE(std::size_t(0), std::size_t(1), std::size_t(2));
	const auto check = [&] (auto zero)
	{
		using element_type = decltype(zero);
		const auto type = numerical_type_of<element_type>::value;
		const auto operand = make_sequence_operand<element_type>(
			extents,
			make_candidates(count)
		);
		const auto signed_axis = static_cast<std::ptrdiff_t>(axis);

		const auto values = rexlib::sort(operand, signed_axis, context);
		const auto indices = rexlib::argsort(operand, signed_axis, context);

		const auto expected =
			sort_serially(extents, axis, download<element_type>(operand));
		CHECK( values.get_descriptor() == make_descriptor(extents, type) );
		CHECK(
			indices.get_descriptor() ==
			make_descriptor(extents, numerical_type::int64)
		);
		CHECK( download<element_type>(values) == expected.first );
		CHECK( download<std::int64_t>(indices) == expected.second );
	};

	check(bool());
	check(std::int8_t());
	check(std::int16_t());
	check(std::int32_t());
	check(std::int64_t());
	check(std::uint8_t());
	check(std::uint16_t());
	check(std::uint32_t());
	check(std::uint64_t());
	check(float16_t());
	check(float32_t());
	check(float64_t());
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sort and argsort arrange a long line as a stable sort does",
	"[array_sorting]"
)
{
	// A line long enough for a device to split it, alone and beside others,
	// which are along the last axis or along the first.
	const std::size_t line_size = 200003;
	const auto line_count = GENERATE(std::size_t(1), std::size_t(3));
	const auto axis = GENERATE(std::size_t(0), std::size_t(2));
	std::vector<std::size_t> extents = { line_count, 1, line_count };
	extents[axis] = line_size;
	const auto count = count_elements(extents);
	// Stretches of 700 equal elements.
	std::vector<element_value> candidates;
	candidates.reserve(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		candidates.emplace_back(static_cast<double>((i / 700 * 37) % 101));
	}
	const auto operand =
		make_sequence_operand<float32_t>(extents, candidates);
	const auto signed_axis = static_cast<std::ptrdiff_t>(axis);

	const auto values = rexlib::sort(operand, signed_axis, context);
	const auto indices = rexlib::argsort(operand, signed_axis, context);

	const auto expected =
		sort_serially(extents, axis, download<float32_t>(operand));
	CHECK( download<float32_t>(values) == expected.first );
	CHECK( download<std::int64_t>(indices) == expected.second );
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sort and argsort put a not-a-number after every number",
	"[array_sorting]"
)
{
	const auto check = [this] (auto zero)
	{
		using element_type = decltype(zero);
		const auto operand = make_sequence_operand<element_type>(
			{ 6 },
			{ 1, not_a_number, infinite, -infinite, not_a_number, 2 }
		);

		const auto sorted = rexlib::sort(operand, 0, context);
		const auto indices = rexlib::argsort(operand, 0, context);

		check_values<std::int64_t>(indices, { 6 }, { 3, 0, 5, 2, 1, 4 });
		const auto values = download<element_type>(sorted);
		CHECK( widen(values[0]) == -infinite );
		CHECK( widen(values[1]) == 1 );
		CHECK( widen(values[2]) == 2 );
		CHECK( widen(values[3]) == infinite );
		CHECK( std::isnan(widen(values[4])) );
		CHECK( std::isnan(widen(values[5])) );
	};

	check(float16_t());
	check(float32_t());
	check(float64_t());
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sort and argsort keep the order of zeros of opposite signs",
	"[array_sorting]"
)
{
	const auto operand = make_sequence_operand<float64_t>(
		{ 5 },
		{ 1, -0.0, 0.0, -0.0, -1 }
	);

	const auto sorted = rexlib::sort(operand, 0, context);
	const auto indices = rexlib::argsort(operand, 0, context);

	check_values<std::int64_t>(indices, { 5 }, { 4, 1, 2, 3, 0 });
	const auto values = download<float64_t>(sorted);
	CHECK( values[0] == -1 );
	CHECK( std::signbit(values[1]) );
	CHECK_FALSE( std::signbit(values[2]) );
	CHECK( std::signbit(values[3]) );
	CHECK( values[4] == 1 );
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis at the indices of argsort gives the sorted array",
	"[array_sorting]"
)
{
	const std::vector<std::size_t> extents = { 3, 4, 5 };
	const auto operand =
		make_sequence_operand<float32_t>(extents, make_candidates(60));
	const auto axis = GENERATE(0, 1, 2);

	const auto indices = rexlib::argsort(operand, axis, context);
	const auto taken = download<float32_t>(
		rexlib::take_along_axis(operand, indices, axis, context)
	);
	const auto sorted =
		download<float32_t>(rexlib::sort(operand, axis, context));

	CHECK( taken == sorted );
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sort and argsort of a view follow its axes",
	"[array_sorting]"
)
{
	auto operand = make_sequence_operand<float32_t>(
		{ 2, 4 },
		{ 10, 13, 11, 12, 23, 20, 22, 21 }
	);
	const auto &descriptor = operand.get_descriptor();

	SECTION( "transposed" )
	{
		// The view has four rows of two elements: 10 23, 13 20, 11 22 and
		// 12 21.
		const array transposed(
			operand.share_storage(),
			array_descriptor(
				descriptor.get_layout().transpose(),
				descriptor.get_data_type()
			)
		);

		check_values<float32_t>(
			rexlib::sort(transposed, 0, context),
			{ 4, 2 },
			{ 10, 20, 11, 21, 12, 22, 13, 23 }
		);
		check_values<std::int64_t>(
			rexlib::argsort(transposed, 0, context),
			{ 4, 2 },
			{ 0, 1, 2, 3, 3, 2, 1, 0 }
		);
	}

	SECTION( "reversed and strided" )
	{
		// The view has two rows of two elements: 12 13 and 21 20.
		const std::vector<std::size_t> extents = { 2, 2 };
		const std::vector<std::ptrdiff_t> strides = { 4, -2 };
		const array reversed(
			operand.share_storage(),
			array_descriptor(
				strided_layout::make_custom_layout(
					make_span(extents),
					make_span(strides),
					3
				),
				descriptor.get_data_type()
			)
		);

		check_values<float32_t>(
			rexlib::sort(reversed, 1, context),
			{ 2, 2 },
			{ 12, 13, 20, 21 }
		);
		check_values<std::int64_t>(
			rexlib::argsort(reversed, 1, context),
			{ 2, 2 },
			{ 0, 1, 1, 0 }
		);
	}
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sort and argsort write into the output given",
	"[array_sorting]"
)
{
	const auto operand =
		make_sequence_operand<float32_t>({ 2, 3 }, { 4, 9, 6, 8, 2, 7 });
	auto values = empty(
		make_descriptor({ 2, 3 }, numerical_type::float32),
		memory_resource_affinity::device,
		context
	);
	auto indices = empty(
		make_descriptor({ 2, 3 }, numerical_type::int64),
		memory_resource_affinity::device,
		context
	);

	const auto sorted = rexlib::sort(operand, 1, context, &values);
	const auto located = rexlib::argsort(operand, 1, context, &indices);

	CHECK( sorted.get_storage() == values.get_storage() );
	CHECK( located.get_storage() == indices.get_storage() );
	check_values<float32_t>(values, { 2, 3 }, { 4, 6, 9, 2, 7, 8 });
	check_values<std::int64_t>(indices, { 2, 3 }, { 0, 2, 1, 1, 2, 0 });
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sort and argsort write into their operand",
	"[array_sorting]"
)
{
	const std::vector<std::size_t> extents = { 3, 40, 7 };
	const auto axis = GENERATE(0, 1, 2);
	const auto candidates = make_candidates(count_elements(extents));
	auto sorted = make_sequence_operand<std::int64_t>(extents, candidates);
	auto located = make_sequence_operand<std::int64_t>(extents, candidates);
	const auto expected = sort_serially(
		extents,
		static_cast<std::size_t>(axis),
		download<std::int64_t>(sorted)
	);

	rexlib::sort(sorted, axis, context, &sorted);
	rexlib::argsort(located, axis, context, &located);

	CHECK( download<std::int64_t>(sorted) == expected.first );
	CHECK( download<std::int64_t>(located) == expected.second );
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sort and argsort of an array without elements give one without elements",
	"[array_sorting]"
)
{
	const auto operand = make_sequence_operand<float32_t>({ 0, 3 }, {});
	const auto axis = GENERATE(0, 1);

	const auto sorted = rexlib::sort(operand, axis, context);
	const auto located = rexlib::argsort(operand, axis, context);

	CHECK(
		sorted.get_descriptor() ==
		make_descriptor({ 0, 3 }, numerical_type::float32)
	);
	CHECK(
		located.get_descriptor() ==
		make_descriptor({ 0, 3 }, numerical_type::int64)
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"sort and argsort reject a complex operand",
	"[array_sorting]"
)
{
	const auto single = make_rejected_operand<std::complex<float32_t>>();
	const auto double_precision =
		make_rejected_operand<std::complex<float64_t>>();

	CHECK_THROWS_AS( rexlib::sort(single, 0, context), std::invalid_argument );
	CHECK_THROWS_AS(
		rexlib::sort(double_precision, 0, context),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		rexlib::argsort(single, 0, context),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		rexlib::argsort(double_precision, 0, context),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"top_k gives the largest elements of each line, in decreasing order, "
	"and their positions",
	"[array_sorting]"
)
{
	const auto operand = make_sequence_operand<float32_t>(
		{ 2, 4 },
		{ 10, 13, 11, 12, 23, 20, 22, 21 }
	);

	SECTION( "along the last axis" )
	{
		const auto selection = rexlib::top_k(operand, 2, 1, context);

		check_values<float32_t>(selection.first, { 2, 2 }, { 13, 12, 23, 22 });
		check_values<std::int64_t>(selection.second, { 2, 2 }, { 1, 3, 0, 2 });
	}

	SECTION( "along the first axis" )
	{
		const auto selection = rexlib::top_k(operand, 1, 0, context);

		check_values<float32_t>(selection.first, { 1, 4 }, { 23, 20, 22, 21 });
		check_values<std::int64_t>(selection.second, { 1, 4 }, { 1, 1, 1, 1 });
	}

	SECTION( "along an axis counted from the end" )
	{
		const auto selection = rexlib::top_k(operand, 1, -2, context);

		check_values<float32_t>(selection.first, { 1, 4 }, { 23, 20, 22, 21 });
		check_values<std::int64_t>(selection.second, { 1, 4 }, { 1, 1, 1, 1 });
	}
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"top_k selects along each axis as a stable sort does",
	"[array_sorting]"
)
{
	// Along the last axis the lines are selected one by one. Along the
	// others the lines across the more local axes are selected together.
	const std::vector<std::size_t> extents = { 4, 5, 128 };
	const auto count = count_elements(extents);
	const auto axis = GENERATE(std::size_t(0), std::size_t(1), std::size_t(2));
	const auto kept_count = GENERATE_COPY(
		std::size_t(1),
		std::size_t(3),
		extents[axis]
	);
	const auto kept_extents = replace_extent(extents, axis, kept_count);
	const auto check = [&] (auto zero)
	{
		using element_type = decltype(zero);
		const auto operand = make_sequence_operand<element_type>(
			extents,
			make_candidates(count)
		);

		const auto selection = rexlib::top_k(
			operand,
			kept_count,
			static_cast<std::ptrdiff_t>(axis),
			context
		);

		const auto expected = select_largest_serially(
			extents,
			axis,
			kept_count,
			download<element_type>(operand)
		);
		CHECK(
			selection.first.get_descriptor() ==
			make_descriptor(
				kept_extents,
				numerical_type_of<element_type>::value
			)
		);
		CHECK(
			selection.second.get_descriptor() ==
			make_descriptor(kept_extents, numerical_type::int64)
		);
		CHECK(
			download<element_type>(selection.first) ==
			expected.first
		);
		CHECK(
			download<std::int64_t>(selection.second) ==
			expected.second
		);
	};

	check(bool());
	check(std::int8_t());
	check(std::int16_t());
	check(std::int32_t());
	check(std::int64_t());
	check(std::uint8_t());
	check(std::uint16_t());
	check(std::uint32_t());
	check(std::uint64_t());
	check(float16_t());
	check(float32_t());
	check(float64_t());
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"top_k selects from a long line as a stable sort does",
	"[array_sorting]"
)
{
	// A line long enough for a device to split it, alone and beside
	// another.
	const std::size_t line_size = 400000;
	const auto line_count = GENERATE(std::size_t(1), std::size_t(2));
	const auto kept_count = GENERATE(std::size_t(1), std::size_t(6000));
	const std::vector<std::size_t> extents = { line_count, 1, line_size };
	const auto count = count_elements(extents);
	// Stretches of 5000 equal elements, the largest far from both ends.
	std::vector<element_value> candidates;
	candidates.reserve(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		candidates.emplace_back(static_cast<double>((i / 5000) % 50));
	}
	const auto operand =
		make_sequence_operand<float32_t>(extents, candidates);

	const auto selection = rexlib::top_k(operand, kept_count, 2, context);

	const auto expected = select_largest_serially(
		extents,
		2,
		kept_count,
		download<float32_t>(operand)
	);
	CHECK(
		download<float32_t>(selection.first) ==
		expected.first
	);
	CHECK(
		download<std::int64_t>(selection.second) ==
		expected.second
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"top_k puts the smaller position first among equal elements",
	"[array_sorting]"
)
{
	const auto operand = make_sequence_operand<std::int32_t>(
		{ 8 },
		{ 5, 7, 5, 7, 5, 7, 5, 7 }
	);

	const auto selection = rexlib::top_k(operand, 6, 0, context);

	check_values<std::int32_t>(selection.first, { 6 }, { 7, 7, 7, 7, 5, 5 });
	check_values<std::int64_t>(selection.second, { 6 }, { 1, 3, 5, 7, 0, 2 });
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"top_k counts a not-a-number as larger than every number",
	"[array_sorting]"
)
{
	const auto check = [this] (auto zero)
	{
		using element_type = decltype(zero);
		const auto operand = make_sequence_operand<element_type>(
			{ 6 },
			{ 1, not_a_number, infinite, -infinite, not_a_number, 2 }
		);

		const auto selection = rexlib::top_k(operand, 4, 0, context);

		check_values<std::int64_t>(selection.second, { 4 }, { 1, 4, 2, 5 });
		const auto values = download<element_type>(selection.first);
		CHECK( std::isnan(widen(values[0])) );
		CHECK( std::isnan(widen(values[1])) );
		CHECK( widen(values[2]) == infinite );
		CHECK( widen(values[3]) == 2 );
	};

	check(float16_t());
	check(float32_t());
	check(float64_t());
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"top_k takes a negative zero and a positive zero as equal",
	"[array_sorting]"
)
{
	const auto operand = make_sequence_operand<float64_t>(
		{ 4 },
		{ -1, -0.0, 0.0, -0.0 }
	);

	const auto selection = rexlib::top_k(operand, 3, 0, context);

	check_values<std::int64_t>(selection.second, { 3 }, { 1, 2, 3 });
	const auto values = download<float64_t>(selection.first);
	CHECK( std::signbit(values[0]) );
	CHECK_FALSE( std::signbit(values[1]) );
	CHECK( std::signbit(values[2]) );
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"top_k of one element gives amax and argmax",
	"[array_sorting]"
)
{
	const std::vector<std::size_t> extents = { 2, 3, 2 };
	const auto operand = make_sequence_operand<float32_t>(
		extents,
		{ 4, 9, 7, 1, 5, 8, 3, 3, 6, 2, 0, 5 }
	);
	const auto axis = GENERATE(0, 1, 2);
	const std::array<std::ptrdiff_t, 1> axes = {{ axis }};

	const auto selection = rexlib::top_k(operand, 1, axis, context);

	const auto largest = rexlib::amax(operand, make_span(axes), true, context);
	const auto positions =
		rexlib::argmax(operand, make_span(axes), true, context);
	CHECK( selection.first.get_descriptor() == largest.get_descriptor() );
	CHECK( selection.second.get_descriptor() == positions.get_descriptor() );
	CHECK(
		download<float32_t>(selection.first) ==
		download<float32_t>(largest)
	);
	CHECK(
		download<std::int64_t>(selection.second) ==
		download<std::int64_t>(positions)
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"take_along_axis at the indices of top_k gives its values",
	"[array_sorting]"
)
{
	const std::vector<std::size_t> extents = { 3, 4, 5 };
	const auto operand =
		make_sequence_operand<float32_t>(extents, make_candidates(60));
	const auto axis = GENERATE(0, 1, 2);

	const auto selection = rexlib::top_k(operand, 2, axis, context);

	const auto taken =
		rexlib::take_along_axis(operand, selection.second, axis, context);
	CHECK( taken.get_descriptor() == selection.first.get_descriptor() );
	CHECK(
		download<float32_t>(taken) ==
		download<float32_t>(selection.first)
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"top_k of a view follows its axes",
	"[array_sorting]"
)
{
	auto operand = make_sequence_operand<float32_t>(
		{ 2, 4 },
		{ 10, 13, 11, 12, 23, 20, 22, 21 }
	);
	const auto &descriptor = operand.get_descriptor();

	SECTION( "transposed" )
	{
		// The view has four rows of two elements: 10 23, 13 20, 11 22 and
		// 12 21.
		const array transposed(
			operand.share_storage(),
			array_descriptor(
				descriptor.get_layout().transpose(),
				descriptor.get_data_type()
			)
		);

		const auto along_rows = rexlib::top_k(transposed, 1, 1, context);
		const auto along_columns = rexlib::top_k(transposed, 2, 0, context);

		check_values<float32_t>(
			along_rows.first,
			{ 4, 1 },
			{ 23, 20, 22, 21 }
		);
		check_values<std::int64_t>(
			along_rows.second,
			{ 4, 1 },
			{ 1, 1, 1, 1 }
		);
		check_values<float32_t>(
			along_columns.first,
			{ 2, 2 },
			{ 13, 23, 12, 22 }
		);
		check_values<std::int64_t>(
			along_columns.second,
			{ 2, 2 },
			{ 1, 0, 3, 2 }
		);
	}

	SECTION( "reversed and strided" )
	{
		// The view has two rows of two elements: 12 13 and 21 20.
		const std::vector<std::size_t> extents = { 2, 2 };
		const std::vector<std::ptrdiff_t> strides = { 4, -2 };
		const array reversed(
			operand.share_storage(),
			array_descriptor(
				strided_layout::make_custom_layout(
					make_span(extents),
					make_span(strides),
					3
				),
				descriptor.get_data_type()
			)
		);

		const auto along_rows = rexlib::top_k(reversed, 2, 1, context);
		const auto along_columns = rexlib::top_k(reversed, 1, 0, context);

		check_values<float32_t>(
			along_rows.first,
			{ 2, 2 },
			{ 13, 12, 21, 20 }
		);
		check_values<std::int64_t>(
			along_rows.second,
			{ 2, 2 },
			{ 1, 0, 0, 1 }
		);
		check_values<float32_t>(along_columns.first, { 1, 2 }, { 21, 20 });
		check_values<std::int64_t>(along_columns.second, { 1, 2 }, { 1, 1 });
	}
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"top_k writes into the outputs given",
	"[array_sorting]"
)
{
	const auto operand =
		make_sequence_operand<float32_t>({ 2, 3 }, { 4, 9, 6, 8, 2, 7 });
	auto values = empty(
		make_descriptor({ 2, 2 }, numerical_type::float32),
		memory_resource_affinity::device,
		context
	);
	auto indices = empty(
		make_descriptor({ 2, 2 }, numerical_type::int64),
		memory_resource_affinity::device,
		context
	);

	const auto selection =
		rexlib::top_k(operand, 2, 1, context, &values, &indices);

	CHECK( selection.first.get_storage() == values.get_storage() );
	CHECK( selection.second.get_storage() == indices.get_storage() );
	check_values<float32_t>(values, { 2, 2 }, { 9, 6, 8, 7 });
	check_values<std::int64_t>(indices, { 2, 2 }, { 1, 2, 0, 2 });
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"top_k of no elements gives outputs without elements",
	"[array_sorting]"
)
{
	const auto operand =
		make_sequence_operand<float32_t>({ 2, 3 }, { 4, 9, 6, 8, 2, 7 });

	const auto along_rows = rexlib::top_k(operand, 0, 1, context);
	const auto along_columns = rexlib::top_k(operand, 0, 0, context);

	CHECK(
		along_rows.first.get_descriptor() ==
		make_descriptor({ 2, 0 }, numerical_type::float32)
	);
	CHECK(
		along_rows.second.get_descriptor() ==
		make_descriptor({ 2, 0 }, numerical_type::int64)
	);
	CHECK(
		along_columns.first.get_descriptor() ==
		make_descriptor({ 0, 3 }, numerical_type::float32)
	);
	CHECK(
		along_columns.second.get_descriptor() ==
		make_descriptor({ 0, 3 }, numerical_type::int64)
	);
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"top_k rejects more elements than the axis has",
	"[array_sorting]"
)
{
	const auto operand =
		make_sequence_operand<float32_t>({ 2, 3 }, { 4, 9, 6, 8, 2, 7 });

	CHECK_THROWS_AS(
		rexlib::top_k(operand, 4, 1, context),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		rexlib::top_k(operand, 3, 0, context),
		std::invalid_argument
	);
	const auto admitted = rexlib::top_k(operand, 3, 1, context);
	CHECK( admitted.first.get_storage() != nullptr );
}

TEST_CASE_METHOD(
	reduction_verb_fixture,
	"top_k rejects a complex operand",
	"[array_sorting]"
)
{
	const auto single = make_rejected_operand<std::complex<float32_t>>();
	const auto double_precision =
		make_rejected_operand<std::complex<float64_t>>();

	CHECK_THROWS_AS(
		rexlib::top_k(single, 1, 0, context),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		rexlib::top_k(double_precision, 1, 0, context),
		std::invalid_argument
	);
}
