// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>

#include <rexlib/core/layout/strided_layout.hpp>

#include <algorithm>
#include <array>
#include <stdexcept>
#include <tuple>
#include <vector>

using namespace rexlib;
using Catch::Generators::table;

template <std::size_t N>
static
strided_layout make_custom_layout(
	const std::array<std::size_t, N> &extents,
	const std::array<std::ptrdiff_t, N> &strides,
	std::ptrdiff_t offset
)
{
	return strided_layout::make_custom_layout(
		rexlib::make_span(extents),
		rexlib::make_span(strides),
		offset
	);
}

static
strided_layout make_test_layout()
{
	const std::array<std::size_t, 6> extents =
	{
		120,
		56,
		24,
		1,
		10,
		8
	};
	const std::array<std::ptrdiff_t, 6> strides =
	{
		860160,
		7680,
		320,
		160,
		16,
		2
	};
	const auto offset = 20;

	return make_custom_layout(extents, strides, offset);
}

TEST_CASE(
	"make_contiguous_layout should create a strided_layout with the expected "
	"extents and strides",
	"[strided_layout]"
)
{
	const std::vector<std::size_t> extents = {120, 56, 24, 1, 10, 8};
	const auto layout = strided_layout::make_contiguous_layout(
		rexlib::make_span(extents)
	);

	std::vector<std::size_t> obtained_extents;
	layout.get_extents(obtained_extents);
	REQUIRE( obtained_extents == extents );

	std::vector<std::ptrdiff_t> obtained_strides;
	layout.get_strides(obtained_strides);
	const std::vector<std::ptrdiff_t> expected_strides =
	{
		107520,
		1920,
		80,
		80,
		8,
		1
	};
	CHECK( obtained_strides == expected_strides );

	CHECK( layout.get_offset() == 0 );
	CHECK( layout.get_rank() == extents.size() );
}

TEST_CASE(
	"make_custom_layout should create a strided_layout with expected extents "
	"and strides",
	"[strided_layout]"
)
{
	const std::vector<std::size_t> extents = {120, 56, 24, 1, 10, 8};
	const std::vector<std::ptrdiff_t> strides =
	{
		107520,
		7680,
		320,
		160,
		16,
		2
	};
	const auto offset = 1234;
	const auto layout = strided_layout::make_custom_layout(
		rexlib::make_span(extents),
		rexlib::make_span(strides),
		offset
	);

	std::vector<std::size_t> obtained_extents;
	layout.get_extents(obtained_extents);
	REQUIRE( obtained_extents == extents );

	std::vector<std::ptrdiff_t> obtained_strides;
	layout.get_strides(obtained_strides);
	CHECK( obtained_strides == strides );

	CHECK( layout.get_offset() == offset );
	CHECK( layout.get_rank() == extents.size() );
}

TEST_CASE(
	"make_custom_layout with inhomogeneous arrays should throw",
	"[strided_layout]"
)
{
	const std::vector<std::size_t> extents = {120, 56, 24, 1, 10, 8};
	const std::vector<std::ptrdiff_t> strides =
	{
		107520,
		7680,
		160,
		16,
		2
	};
	const auto offset = 1234;

	CHECK_THROWS_MATCHES(
		strided_layout::make_custom_layout(
			rexlib::make_span(extents),
			rexlib::make_span(strides),
			offset
		),
		std::invalid_argument,
		Catch::Matchers::Message(
			"Extents and strides must have the same number of elements"
		)
	);
}

TEST_CASE(
	"default constructed strided_layout should have no axes and an offset of "
	"zero",
	"[strided_layout]"
)
{
	const strided_layout layout;

	std::vector<std::size_t> obtained_extents;
	layout.get_extents(obtained_extents);
	const std::vector<std::size_t> expected_extents;
	REQUIRE( obtained_extents == expected_extents );

	std::vector<std::ptrdiff_t> obtained_strides;
	layout.get_strides(obtained_strides);
	const std::vector<std::ptrdiff_t> expected_strides;
	CHECK( obtained_strides == expected_strides );

	CHECK( layout.get_offset() == 0 );
	CHECK( layout.get_rank() == 0 );
}

TEST_CASE(
	"compute_storage_requirement in strided_layout should return the correct "
	"size",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::size_t expected_storage =
		20 + 7*2 + 9*16 + 23*320 + 55*7680 + 119*860160 + 1;
	CHECK( layout.compute_storage_requirement() == expected_storage );
}

TEST_CASE(
	"compute_storage_requirement in strided_layout should return 0 if there "
	"is a zero-sized axis",
	"[strided_layout]"
)
{
	std::array<std::size_t, 6> extents =
	{
		120,
		56,
		0,
		1,
		10,
		8
	};
	const auto layout = strided_layout::make_contiguous_layout(
		rexlib::make_span(extents)
	);

	CHECK( layout.compute_storage_requirement() == 0 );
}

TEST_CASE(
	"compute_element_count in strided_layout should return the hyper volume "
	"of the layout",
	"[strided_layout]"
)
{
	std::array<std::size_t, 6> extents =
	{
		120,
		56,
		40,
		1,
		10,
		8
	};
	const auto layout = strided_layout::make_contiguous_layout(
		rexlib::make_span(extents)
	);

	CHECK( layout.compute_element_count() == 120*56*40*1*10*8 );
}

TEST_CASE(
	"Calling extents_equal on a default constructed strided_layout should "
	"only return true if the provided extents are empty",
	"[strided_layout]"
)
{
	const std::array<std::size_t, 2> extents = {20, 4};

	strided_layout layout;

	CHECK( layout.extents_equal({}) == true );
	CHECK( layout.extents_equal(rexlib::make_span(extents)) == false );
}

TEST_CASE(
	"Calling extents_equal on a strided_layout should return false if "
	"different rank",
	"[strided_layout]"
)
{
	const std::array<std::size_t, 2> extents1 = {20, 4};
	const std::array<std::size_t, 1> extents2 = {4};

	const auto layout = strided_layout::make_contiguous_layout(
		rexlib::make_span(extents1)
	);

	CHECK( layout.extents_equal(rexlib::make_span(extents2)) == false );
}

TEST_CASE(
	"Calling extents_equal on a strided_layout should return false if the "
	"extent of an axis mismatches",
	"[strided_layout]"
)
{
	const std::array<std::size_t, 2> extents1 = {20, 4};
	const std::array<std::size_t, 2> extents2 = {20, 1};

	const auto layout = strided_layout::make_contiguous_layout(
		rexlib::make_span(extents1)
	);

	CHECK( layout.extents_equal(rexlib::make_span(extents2)) == false );
}

TEST_CASE(
	"Calling extents_equal on a strided_layout should return true if extents "
	"match",
	"[strided_layout]"
)
{
	const std::array<std::size_t, 4> extents1 = {20, 4, 60, 2};
	const std::array<std::size_t, 4> extents2 = {20, 4, 60, 2};

	const auto layout = strided_layout::make_contiguous_layout(
		rexlib::make_span(extents1)
	);

	CHECK( layout.extents_equal(rexlib::make_span(extents2)) == true );
}

TEST_CASE(
	"apply_subscripts in strided_layout should implicitly fill the reminding "
	"axes",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<dynamic_subscript> subscripts =
	{
		1
	};

	const auto result = layout.apply_subscripts(rexlib::make_span(subscripts));

	std::vector<std::size_t> obtained_extents;
	result.get_extents(obtained_extents);
	const std::vector<std::size_t> expected_extents =
	{
		56,
		24,
		1,
		10,
		8
	};
	REQUIRE( obtained_extents == expected_extents );

	std::vector<std::ptrdiff_t> obtained_strides;
	result.get_strides(obtained_strides);
	const std::vector<std::ptrdiff_t> expected_strides =
	{
		7680,
		320,
		160,
		16,
		2
	};
	REQUIRE( obtained_strides == expected_strides );

	CHECK( result.get_offset() == layout.get_offset() + 1*860160 );
}

TEST_CASE(
	"apply_subscripts in strided_layout should implicitly fill the reminding "
	"axes after an ellipsis",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<dynamic_subscript> subscripts =
	{
		ellipsis(),
		1
	};

	const auto result = layout.apply_subscripts(rexlib::make_span(subscripts));

	std::vector<std::size_t> obtained_extents;
	result.get_extents(obtained_extents);
	const std::vector<std::size_t> expected_extents =
	{
		120,
		56,
		24,
		1,
		10
	};
	REQUIRE( obtained_extents == expected_extents );

	std::vector<std::ptrdiff_t> obtained_strides;
	result.get_strides(obtained_strides);
	const std::vector<std::ptrdiff_t> expected_strides =
	{
		860160,
		7680,
		320,
		160,
		16
	};
	REQUIRE( obtained_strides == expected_strides );

	CHECK( result.get_offset() == layout.get_offset() + 1*2 );
}

TEST_CASE(
	"apply_subscripts in strided_layout with a complex subscript should "
	"produce the expected result",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<dynamic_subscript> subscripts =
	{
		odd(), // Selects half of the elements in the axis with 120 elements
		new_axis(), // Inserts phantom axis between 120 and 56 sized axes
		ellipsis(), // Absorbs 56 and 24 sized axes.
		0, // Squeezes 1-sized axis
		even(), // Selects half of the elements in the axis with 10 elements
		new_axis(), // Inserts an axis between 10 and 8 sized axes
		new_axis(), // Inserts an axis between 10 and 8 sized axes
		6 // Selects the 7th element in the 8 element axis
	};

	const auto result = layout.apply_subscripts(rexlib::make_span(subscripts));

	std::vector<std::size_t> obtained_extents;
	result.get_extents(obtained_extents);
	const std::vector<std::size_t> expected_extents =
	{
		60,
		1,
		56,
		24,
		5,
		1,
		1
	};
	REQUIRE( obtained_extents == expected_extents );

	std::vector<std::ptrdiff_t> obtained_strides;
	result.get_strides(obtained_strides);
	const std::vector<std::ptrdiff_t> expected_strides =
	{
		1720320,
		0,
		7680,
		320,
		32,
		0,
		0
	};
	REQUIRE( obtained_strides == expected_strides );

	const std::ptrdiff_t expected_offset = 860192;
	CHECK( result.get_offset() == expected_offset );
}

TEST_CASE(
	"apply_subscripts with no subscripts in a default constructed layout "
	"should succeed",
	"[strided_layout]"
)
{
	const strided_layout layout;
	const std::vector<dynamic_subscript> subscripts;

	const auto result = layout.apply_subscripts(rexlib::make_span(subscripts));

	const strided_layout expected_layout;
	CHECK( result == expected_layout );
}

TEST_CASE(
	"apply_subscripts with an ellipsis in a default constructed layout should "
	"succeed",
	"[strided_layout]"
)
{
	const strided_layout layout;
	const std::vector<dynamic_subscript> subscripts =
	{
		ellipsis()
	};

	const auto result = layout.apply_subscripts(rexlib::make_span(subscripts));

	const strided_layout expected_layout;
	CHECK( result == expected_layout );
}

TEST_CASE(
	"apply_subscripts with a new_axis in a default constructed layout should "
	"succeed",
	"[strided_layout]"
)
{
	const strided_layout layout;
	const std::vector<dynamic_subscript> subscripts =
	{
		new_axis()
	};

	const auto result = layout.apply_subscripts(rexlib::make_span(subscripts));

	const std::array<std::size_t, 1> expected_extents = {1};
	const std::array<std::ptrdiff_t, 1> expected_strides = {0};
	const std::ptrdiff_t expected_offset = 0;
	const auto expected_layout = make_custom_layout(
		expected_extents,
		expected_strides,
		expected_offset
	);

	CHECK( result == expected_layout );
}

TEST_CASE(
	"apply_subscripts in strided_layout with two ellipsis should throw",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<dynamic_subscript> subscripts =
	{
		ellipsis(),
		new_axis(),
		ellipsis()
	};

	CHECK_THROWS_MATCHES(
		layout.apply_subscripts(rexlib::make_span(subscripts)),
		std::invalid_argument,
		Catch::Matchers::Message(
			"Two ellipsis tags were encountered when processing subscripts"
		)
	);
}

TEST_CASE(
	"apply_subscripts in strided_layout with too many subscripts should throw",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<dynamic_subscript> subscripts =
	{
		6,
		2,
		2,
		odd(),
		even(),
		all(),
		2
	};

	CHECK_THROWS_MATCHES(
		layout.apply_subscripts(rexlib::make_span(subscripts)),
		std::invalid_argument,
		Catch::Matchers::Message(
			"An index subscript was encountered, but there are no more axes to "
			"process"
		)
	);
}

TEST_CASE(
	"apply_subscripts in strided_layout with too many subscripts and ellipsis "
	"should throw",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<dynamic_subscript> subscripts =
	{
			6,
			2,
			2,
			ellipsis(),
			odd(),
			even(),
			all(),
			2
	};

	CHECK_THROWS_MATCHES(
		layout.apply_subscripts(rexlib::make_span(subscripts)),
		std::invalid_argument,
		Catch::Matchers::Message(
			"A slice subscript was encountered, but there are no more axes to "
			"process"
		)
	);
}

TEST_CASE(
	"apply_subscripts in strided_layout with out of bounds index should throw",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<dynamic_subscript> subscripts =
	{
		120
	};

	CHECK_THROWS_AS(
		layout.apply_subscripts(rexlib::make_span(subscripts)),
		std::out_of_range
	);
}

TEST_CASE(
	"apply_subscripts in strided_layout with out of bounds index after "
	"ellipsis should throw",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<dynamic_subscript> subscripts =
	{
		ellipsis(),
		8
	};

	CHECK_THROWS_AS(
		layout.apply_subscripts(rexlib::make_span(subscripts)),
		std::out_of_range
	);
}

TEST_CASE(
	"apply_subscripts in strided_layout with out of bounds slice should throw",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<dynamic_subscript> subscripts =
	{
		make_slice(121)
	};

	CHECK_THROWS_AS(
		layout.apply_subscripts(rexlib::make_span(subscripts)),
		std::out_of_range
	);
}

TEST_CASE(
	"apply_subscripts in strided_layout with out of bounds slice after "
	"ellipsis should throw",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<dynamic_subscript> subscripts =
	{
		ellipsis(),
		make_slice(9)
	};

	CHECK_THROWS_AS(
		layout.apply_subscripts(rexlib::make_span(subscripts)),
		std::out_of_range
	);
}

TEST_CASE(
	"apply_subscripts with an index in a default constructed layout should "
	"throw",
	"[strided_layout]"
)
{
	const strided_layout layout;
	const std::vector<dynamic_subscript> subscripts =
	{
		0
	};

	CHECK_THROWS_MATCHES(
		layout.apply_subscripts(rexlib::make_span(subscripts)),
		std::invalid_argument,
		Catch::Matchers::Message(
			"An index subscript was encountered, but there are no more axes to "
			"process"
		)
	);
}

TEST_CASE(
	"apply_subscripts with an slice in a default constructed layout should "
	"throw",
	"[strided_layout]"
)
{
	const strided_layout layout;
	const std::vector<dynamic_subscript> subscripts =
	{
		make_slice(1)
	};

	CHECK_THROWS_MATCHES(
		layout.apply_subscripts(rexlib::make_span(subscripts)),
		std::invalid_argument,
		Catch::Matchers::Message(
			"A slice subscript was encountered, but there are no more axes to "
			"process"
		)
	);
}

TEST_CASE(
	"transpose in strided_layout should reverse the order of its axes",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const auto transposed = layout.transpose();

	std::vector<std::size_t> obtained_extents;
	transposed.get_extents(obtained_extents);
	const std::vector<std::size_t> expected_extents = {8, 10, 1, 24, 56, 120};
	REQUIRE( obtained_extents == expected_extents );

	std::vector<std::ptrdiff_t> obtained_strides;
	transposed.get_strides(obtained_strides);
	const std::vector<std::ptrdiff_t> expected_strides =
	{
		2,
		16,
		160,
		320,
		7680,
		860160
	};
	CHECK( obtained_strides == expected_strides );

	CHECK( transposed.get_offset() == layout.get_offset() );
}

TEST_CASE(
	"transpose in a default constructed strided_layout should return another "
	"empty layout ",
	"[strided_layout]"
)
{
	const strided_layout layout;

	const auto transposed = layout.transpose();

	const strided_layout expected_layout;
	CHECK( transposed == expected_layout );
}

TEST_CASE(
	"permute in strided_layout with valid permutation should correctly alter "
	"the order of the axes",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<std::size_t> permutation = {0, 3, 1, 2, 4, 5};
	const auto permuted = layout.permute(rexlib::make_span(permutation));

	std::vector<std::size_t> obtained_extents;
	permuted.get_extents(obtained_extents);
	const std::vector<std::size_t> expected_extents =
	{
		120,
		1,
		56,
		24,
		10,
		8
	};
	REQUIRE( obtained_extents == expected_extents );

	std::vector<std::ptrdiff_t> obtained_strides;
	permuted.get_strides(obtained_strides);
	const std::vector<std::ptrdiff_t> expected_strides =
	{
		860160,
		160,
		7680,
		320,
		16,
		2
	};
	CHECK( obtained_strides == expected_strides );

	CHECK( permuted.get_offset() == layout.get_offset() );
}

TEST_CASE(
	"permute in strided_layout with valid permutation should throw if not "
	"provided with a correct permutation",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<std::size_t> permutation = {0, 1, 2, 3, 4, 4};

	CHECK_THROWS_MATCHES(
		layout.permute(rexlib::make_span(permutation)),
		std::invalid_argument,
		Catch::Matchers::Message("Index 5 is missing in the axis permutation")
	);
}

TEST_CASE(
	"permute in a default constructed strided_layout and empty permutation "
	"should succeed and return empty permutation",
	"[strided_layout]"
)
{
	const strided_layout layout;
	const std::vector<std::size_t> permutation;

	const auto permuted = layout.permute(rexlib::make_span(permutation));

	const strided_layout expected_layout;
	CHECK( permuted == expected_layout );
}

TEST_CASE(
	"permute in a default constructed strided_layout and non-empty "
	"permutation should throw",
	"[strided_layout]"
)
{
	const strided_layout layout;
	const std::vector<std::size_t> permutation = {0};

	CHECK_THROWS_MATCHES(
		layout.permute(rexlib::make_span(permutation)),
		std::invalid_argument,
		Catch::Matchers::Message(
			"Axis permutation's length does not match the required count"
		)
	);
}

TEST_CASE(
	"matrix_transpose in strided_layout should swap the requested axes",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const auto swapped = layout.matrix_transpose(1, 2);

	std::vector<std::size_t> obtained_extents;
	swapped.get_extents(obtained_extents);
	const std::vector<std::size_t> expected_extents =
	{
		120,
		24,
		56,
		1,
		10,
		8
	};
	REQUIRE( obtained_extents == expected_extents );

	std::vector<std::ptrdiff_t> obtained_strides;
	swapped.get_strides(obtained_strides);
	const std::vector<std::ptrdiff_t> expected_strides =
	{
		860160,
		320,
		7680,
		160,
		16,
		2
	};
	CHECK( obtained_strides == expected_strides );

	CHECK( swapped.get_offset() == layout.get_offset() );
}

TEST_CASE(
	"matrix_transpose in strided_layout should throw when one of the axes is "
	"out of bounds",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();

	CHECK_THROWS_MATCHES(
		layout.matrix_transpose(6, 0),
		std::out_of_range,
		Catch::Matchers::Message("Index 6 is out of bounds for extent 6")
	);
	CHECK_THROWS_MATCHES(
		layout.matrix_transpose(0, 6),
		std::out_of_range,
		Catch::Matchers::Message("Index 6 is out of bounds for extent 6")
	);
}

TEST_CASE(
	"matrix_transpose in default constructed strided_layout should always "
	"fail",
	"[strided_layout]"
)
{
	const strided_layout layout;

	CHECK_THROWS_MATCHES(
		layout.matrix_transpose(0, 0),
		std::out_of_range,
		Catch::Matchers::Message("Index 0 is out of bounds for extent 0")
	);
	CHECK_THROWS_MATCHES(
		layout.matrix_transpose(1, 1),
		std::out_of_range,
		Catch::Matchers::Message("Index 1 is out of bounds for extent 0")
	);
}

TEST_CASE(
	"matrix_diagonal in strided_layout should return a layout with the "
	"diagonal elements",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const auto swapped = layout.matrix_diagonal(-2, 1);

	std::vector<std::size_t> obtained_extents;
	swapped.get_extents(obtained_extents);
	const std::vector<std::size_t> expected_extents =
	{
		120,
		24,
		1,
		8,
		10
	};
	REQUIRE( obtained_extents == expected_extents );

	std::vector<std::ptrdiff_t> obtained_strides;
	swapped.get_strides(obtained_strides);
	const std::vector<std::ptrdiff_t> expected_strides =
	{
		860160,
		320,
		160,
		2,
		7680 + 16,
	};
	CHECK( obtained_strides == expected_strides );

	CHECK( swapped.get_offset() == layout.get_offset() );
}

TEST_CASE(
	"matrix_diagonal in strided_layout should throw when one of the axes is "
	"out of bounds",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();

	CHECK_THROWS_MATCHES(
		layout.matrix_diagonal(6, 0),
		std::out_of_range,
		Catch::Matchers::Message("Index 6 is out of bounds for extent 6")
	);
	CHECK_THROWS_MATCHES(
		layout.matrix_diagonal(0, 6),
		std::out_of_range,
		Catch::Matchers::Message("Index 6 is out of bounds for extent 6")
	);
}

TEST_CASE(
	"matrix_diagonal in default constructed strided_layout should always fail",
	"[strided_layout]"
)
{
	const strided_layout layout;

	CHECK_THROWS_MATCHES(
		layout.matrix_diagonal(0, 0),
		std::out_of_range,
		Catch::Matchers::Message("Index 0 is out of bounds for extent 0")
	);
	CHECK_THROWS_MATCHES(
		layout.matrix_diagonal(1, 0),
		std::out_of_range,
		Catch::Matchers::Message("Index 1 is out of bounds for extent 0")
	);
}

TEST_CASE(
	"squeeze in strided_layout should remove all axes of extent 1",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const auto squeezed = layout.squeeze();

	std::vector<std::size_t> obtained_extents;
	squeezed.get_extents(obtained_extents);
	const std::vector<std::size_t> expected_extents =
	{
		120,
		56,
		24,
		10,
		8
	};
	REQUIRE( obtained_extents == expected_extents );

	std::vector<std::ptrdiff_t> obtained_strides;
	squeezed.get_strides(obtained_strides);
	const std::vector<std::ptrdiff_t> expected_strides =
	{
		860160,
		7680,
		320,
		16,
		2
	};
	CHECK( obtained_strides == expected_strides );

	CHECK( squeezed.get_offset() == 20 );
}

TEST_CASE(
	"squeeze in default constructed strided_layout should return an empty "
	"layout",
	"[strided_layout]"
)
{
	const strided_layout layout;
	const auto squeezed = layout.squeeze();

	const strided_layout expected_layout;
	CHECK( squeezed == expected_layout );
}

TEST_CASE(
	"broadcast_to in strided_layout should fill in the left and promote axes "
	"with extent 1",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<std::size_t> target_extents =
	{
		16,
		40,
		120,
		56,
		24,
		9,
		10,
		8
	};

	const auto broadcasted = layout.broadcast_to(
		rexlib::make_span(target_extents)
	);

	std::vector<std::size_t> obtained_extents;
	broadcasted.get_extents(obtained_extents);
	REQUIRE( obtained_extents == target_extents );

	std::vector<std::ptrdiff_t> obtained_strides;
	broadcasted.get_strides(obtained_strides);
	const std::vector<std::ptrdiff_t> expected_strides =
	{
		0,
		0,
		860160,
		7680,
		320,
		0,
		16,
		2
	};
	CHECK( obtained_strides == expected_strides );

	CHECK( broadcasted.get_offset() == 20 );
}

TEST_CASE(
	"broadcast_to in strided_layout should alias when extents are unchanged",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<std::size_t> target_extents =
	{
		120,
		56,
		24,
		1,
		10,
		8
	};

	const auto broadcasted = layout.broadcast_to(
		rexlib::make_span(target_extents)
	);


	CHECK( &broadcasted.get_implementation() == &layout.get_implementation() );
}

TEST_CASE(
	"broadcast_to in a default constructed strided_layout should succeed",
	"[strided_layout]"
)
{
	strided_layout layout;
	const std::vector<std::size_t> target_extents =
	{
		120,
		56,
		24,
		1,
		10,
		8
	};

	const auto broadcasted = layout.broadcast_to(
		rexlib::make_span(target_extents)
	);

	std::vector<std::size_t> obtained_extents;
	broadcasted.get_extents(obtained_extents);
	CHECK( obtained_extents == target_extents );

	std::vector<std::ptrdiff_t> obtained_strides;
	broadcasted.get_strides(obtained_strides);
	const std::vector<std::ptrdiff_t> expected_strides(
		target_extents.size(),
		0
	);
	CHECK( obtained_strides == expected_strides );

	CHECK( broadcasted.get_offset() == 0 );
}

TEST_CASE(
	"broadcast_to in strided_layout should throw when the provided extents "
	"have less axes than the layout",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<std::size_t> target_extents = {56, 24, 1, 10, 8};

	CHECK_THROWS_MATCHES(
		layout.broadcast_to(rexlib::make_span(target_extents)),
		std::invalid_argument,
		Catch::Matchers::Message(
			"Cannot broadcast layout with 6 axes into a shape of 5 dimensions."
		)
	);
}

TEST_CASE(
	"broadcast_to in strided_layout should throw if an axis is not "
	"broadcastable",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::vector<std::size_t> target_extents = {120, 55, 24, 1, 10, 8};

	CHECK_THROWS_MATCHES(
		layout.broadcast_to(rexlib::make_span(target_extents)),
		std::invalid_argument,
		Catch::Matchers::Message(
			"Cannot broadcast axis of extent 56 into an extent of 55."
		)
	);
}

TEST_CASE(
	"value returned specialization of std::hash<strided_layout> should be the "
	"one returned by strided_layout::hash",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	std::hash<strided_layout> hasher;
	CHECK( layout.hash() == hasher(layout) );
}

TEST_CASE(
	"hash of a default-constructed strided_layout should be zero",
	"[strided_layout]"
)
{
	const strided_layout layout;
	CHECK( layout.hash() == 0 );
}

TEST_CASE(
	"hash of a strided_layout should change with axis ordering",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	CHECK( layout.hash() != layout.matrix_transpose().hash() );
}

TEST_CASE(
	"hash of two equal strided_layout should be equal",
	"[strided_layout]"
)
{
	const auto layout1 = make_test_layout();
	const auto layout2 = make_test_layout();
	CHECK( layout1.hash() == layout2.hash() );
}

TEST_CASE(
	"hash of a strided_layout should change when adding a phantom axis",
	"[strided_layout]"
)
{
	const auto layout = make_test_layout();
	const std::array<dynamic_subscript, 1> subscripts = { new_axis() };
	CHECK(
		layout.hash() !=
		layout.apply_subscripts(rexlib::make_span(subscripts)).hash()
	);
}

TEST_CASE(
	"hash of a strided_layout should change when changing the offset",
	"[strided_layout]"
)
{

	const std::vector<std::size_t> extents = {8, 10, 1, 24, 56, 120};
	const std::vector<std::ptrdiff_t> strides = {2, 16, 160, 320, 7680, 860160};
	const auto layout1 = strided_layout::make_custom_layout(
		rexlib::make_span(extents),
		rexlib::make_span(strides),
		1
	);
	const auto layout2 = strided_layout::make_custom_layout(
		rexlib::make_span(extents),
		rexlib::make_span(strides),
		2
	);
	CHECK( layout1.hash() != layout2.hash() );
}

static std::vector<std::size_t> get_layout_extents(const strided_layout &layout)
{
	std::vector<std::size_t> extents;
	layout.get_extents(extents);
	return extents;
}

static std::vector<std::ptrdiff_t> get_layout_strides(
	const strided_layout &layout
)
{
	std::vector<std::ptrdiff_t> strides;
	layout.get_strides(strides);
	return strides;
}

TEST_CASE(
	"squeeze with axes in strided_layout should remove the named axes",
	"[strided_layout]"
)
{
	const auto layout = make_custom_layout<4>(
		{1, 3, 1, 4}, {7, 4, 9, 1}, 5
	);

	SECTION( "named once each" )
	{
		const std::array<std::ptrdiff_t, 2> axes = {-2, 0};
		const auto result = layout.squeeze(make_span(axes));
		CHECK( get_layout_extents(result) ==
			std::vector<std::size_t>{3, 4} );
		CHECK( get_layout_strides(result) ==
			std::vector<std::ptrdiff_t>{4, 1} );
		CHECK( result.get_offset() == 5 );
	}

	SECTION( "named twice" )
	{
		const std::array<std::ptrdiff_t, 2> axes = {2, -2};
		CHECK_THROWS_AS(
			layout.squeeze(make_span(axes)),
			std::invalid_argument
		);
	}

	SECTION( "with an extent other than one" )
	{
		const std::array<std::ptrdiff_t, 1> axes = {1};
		CHECK_THROWS_AS(
			layout.squeeze(make_span(axes)),
			std::invalid_argument
		);
	}

	SECTION( "out of bounds" )
	{
		const std::array<std::ptrdiff_t, 1> axes = {4};
		CHECK_THROWS_AS(
			layout.squeeze(make_span(axes)),
			std::out_of_range
		);
	}
}

TEST_CASE(
	"expand_dims in strided_layout should insert an axis of extent one",
	"[strided_layout]"
)
{
	const auto layout = make_custom_layout<2>({3, 4}, {4, 1}, 2);

	SECTION( "within bounds" )
	{
		std::ptrdiff_t axis;
		std::vector<std::size_t> expected;
		std::tie(axis, expected) = GENERATE(
			table<std::ptrdiff_t, std::vector<std::size_t>>({
				{0, {1, 3, 4}},
				{1, {3, 1, 4}},
				{-1, {3, 4, 1}}
			})
		);

		const auto result = layout.expand_dims(axis);
		CHECK( get_layout_extents(result) == expected );
		CHECK( result.compute_element_count() == 12 );
		CHECK( result.get_offset() == 2 );
	}

	SECTION( "out of bounds" )
	{
		const auto axis = GENERATE(std::ptrdiff_t(3), std::ptrdiff_t(-4));

		CHECK_THROWS_AS( layout.expand_dims(axis), std::out_of_range );
	}
}

TEST_CASE(
	"try_reshape in strided_layout should reshape contiguous layouts",
	"[strided_layout]"
)
{
	const std::array<std::size_t, 3> extents = {2, 3, 4};
	const auto layout = strided_layout::make_contiguous_layout(
		make_span(extents)
	);

	SECTION( "merging axes" )
	{
		const std::array<std::size_t, 2> target = {6, 4};
		strided_layout result;
		REQUIRE( layout.try_reshape(make_span(target), result) );
		CHECK( get_layout_extents(result) == std::vector<std::size_t>{6, 4} );
		CHECK( get_layout_strides(result) ==
			std::vector<std::ptrdiff_t>{4, 1} );
	}

	SECTION( "splitting and inserting axes of extent one" )
	{
		const std::array<std::size_t, 5> target = {1, 4, 3, 1, 2};
		strided_layout result;
		REQUIRE( layout.try_reshape(make_span(target), result) );
		CHECK( get_layout_extents(result) ==
			std::vector<std::size_t>{1, 4, 3, 1, 2} );
		CHECK( result.compute_element_count() == 24 );
		CHECK( result == strided_layout::make_contiguous_layout(
			make_span(target)
		));
	}

	SECTION( "to a scalar" )
	{
		const auto one = strided_layout::make_contiguous_layout(
			make_span(std::array<std::size_t, 2>{1, 1})
		);
		strided_layout result;
		REQUIRE( one.try_reshape(span<const std::size_t>(), result) );
		CHECK( result.get_rank() == 0 );
	}

	SECTION( "with a different element count" )
	{
		const std::array<std::size_t, 2> target = {5, 5};
		strided_layout result;
		CHECK_THROWS_AS(
			layout.try_reshape(make_span(target), result),
			std::invalid_argument
		);
	}
}

TEST_CASE(
	"try_reshape in strided_layout should respect the strides of the layout",
	"[strided_layout]"
)
{
	SECTION( "a transposed layout cannot be flattened" )
	{
		const auto layout = make_custom_layout<2>({3, 2}, {1, 3}, 0);
		const std::array<std::size_t, 1> target = {6};
		strided_layout result;
		CHECK_FALSE( layout.try_reshape(make_span(target), result) );
		CHECK( result.get_rank() == 0 );
	}

	SECTION( "a transposed layout keeps axes that are not merged" )
	{
		const auto layout = make_custom_layout<2>({3, 2}, {1, 3}, 0);
		const std::array<std::size_t, 3> target = {3, 1, 2};
		strided_layout result;
		REQUIRE( layout.try_reshape(make_span(target), result) );
		const auto strides = get_layout_strides(result);
		REQUIRE( strides.size() == 3 );
		CHECK( strides[0] == 1 );
		CHECK( strides[2] == 3 );
	}

	SECTION( "a stepped layout splits its axes" )
	{
		const auto layout = make_custom_layout<2>({4, 6}, {24, 2}, 7);
		const std::array<std::size_t, 3> target = {4, 2, 3};
		strided_layout result;
		REQUIRE( layout.try_reshape(make_span(target), result) );
		CHECK( get_layout_strides(result) ==
			std::vector<std::ptrdiff_t>{24, 6, 2} );
		CHECK( result.get_offset() == 7 );
	}

	SECTION( "a stepped layout cannot merge unchained axes" )
	{
		const auto layout = make_custom_layout<2>({4, 6}, {24, 2}, 0);
		const std::array<std::size_t, 1> target = {24};
		strided_layout result;
		CHECK_FALSE( layout.try_reshape(make_span(target), result) );
	}

	SECTION( "reversed axes merge" )
	{
		const auto layout = make_custom_layout<2>({2, 3}, {-3, -1}, 5);
		const std::array<std::size_t, 1> target = {6};
		strided_layout result;
		REQUIRE( layout.try_reshape(make_span(target), result) );
		CHECK( get_layout_strides(result) ==
			std::vector<std::ptrdiff_t>{-1} );
		CHECK( result.get_offset() == 5 );
	}

	SECTION( "an empty layout always reshapes" )
	{
		const auto layout = make_custom_layout<2>({0, 3}, {1, 7}, 0);
		const std::array<std::size_t, 3> target = {3, 0, 2};
		strided_layout result;
		REQUIRE( layout.try_reshape(make_span(target), result) );
		CHECK( get_layout_extents(result) ==
			std::vector<std::size_t>{3, 0, 2} );
	}
}
