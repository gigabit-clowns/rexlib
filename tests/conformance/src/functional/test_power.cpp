// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/functional/power.hpp>

#include "../fixtures/elementwise_verb_fixture.hpp"

#include <rexlib/ops/power/abs2_operation.hpp>
#include <rexlib/ops/power/cbrt_operation.hpp>
#include <rexlib/ops/power/exp2_operation.hpp>
#include <rexlib/ops/power/exp_operation.hpp>
#include <rexlib/ops/power/expm1_operation.hpp>
#include <rexlib/ops/power/log10_operation.hpp>
#include <rexlib/ops/power/log1p_operation.hpp>
#include <rexlib/ops/power/log2_operation.hpp>
#include <rexlib/ops/power/log_operation.hpp>
#include <rexlib/ops/power/power_operation.hpp>
#include <rexlib/ops/power/reciprocal_operation.hpp>
#include <rexlib/ops/power/softmax_operation.hpp>
#include <rexlib/ops/power/sqrt_operation.hpp>
#include <rexlib/ops/power/square_operation.hpp>

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>
#include <rexlib/core/numerical/numerical_type_domain_tags.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/creation.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::comparison_mode;
using rexlib::test::element_value;
using rexlib::test::result_table;
using rexlib::test::elementwise_verb_fixture;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinULP;

namespace
{

// An array holding the given elements, in memory order.
template <typename T>
array make_array(
	const execution_context &context,
	const std::vector<std::size_t> &extents,
	const std::vector<T> &elements
)
{
	return upload(
		context,
		array_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			numerical_type_of<T>::value
		),
		elements
	);
}

// The exponential of each score relative to the largest one, over the sum
// of them, in extended precision.
template <typename T>
std::vector<long double> stable_softmax(const std::vector<T> &scores)
{
	const auto top = *std::max_element(scores.begin(), scores.end());
	std::vector<long double> result;
	long double total = 0.0L;
	for (const auto score : scores)
	{
		result.push_back(
			std::exp(
				static_cast<long double>(score) -
				static_cast<long double>(top)
			)
		);
		total += result.back();
	}
	for (auto &quotient : result)
	{
		quotient /= total;
	}
	return result;
}

// Check the elements of a result taken at a stride against the softmax of
// the scores taken the same way.
template <typename T>
void check_softmax_line(
	const std::vector<T> &result,
	const std::vector<T> &scores,
	std::size_t first,
	std::size_t stride,
	std::size_t length
)
{
	std::vector<T> line(length);
	for (std::size_t i = 0; i < length; ++i)
	{
		line[i] = scores[first + i * stride];
	}
	const auto expected = stable_softmax(line);
	for (std::size_t i = 0; i < length; ++i)
	{
		INFO( "element " << first + i * stride );
		CHECK_THAT(
			result[first + i * stride],
			WithinULP(static_cast<T>(expected[i]), 4)
		);
	}
}

// The squared modulus of an element, by the definition of it.
struct squared_modulus
{
	template <typename T>
	T operator()(T x) const
	{
		return static_cast<T>(x * x);
	}

	template <typename T>
	T operator()(const std::complex<T> &x) const
	{
		return static_cast<T>(x.real() * x.real() + x.imag() * x.imag());
	}
};

// Scores scattered over a range, the same on every run.
std::vector<float> make_scores(std::size_t length, float offset)
{
	std::vector<float> scores(length);
	for (std::size_t i = 0; i < length; ++i)
	{
		scores[i] =
			offset - static_cast<float>((i * 7919) % 2048) * 0.015625F;
	}
	return scores;
}

} // anonymous namespace

// A result is required exactly only where IEEE-754 requires the operation
// to be correctly rounded, which covers the square, the reciprocal and the
// square root. The library transcendentals carry no such guarantee, so
// those cases are compared within a tolerance for their element type.
//
// The verbs are named with their namespace because <cmath> puts functions
// of the same name in the global one, and naming a verb rather than
// calling it cannot be resolved by its arguments.

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"square multiplies each element by itself",
	"[array_power]"
)
{
	// (2 + i)^2 == 3 + 4i, so the complex case stays exact as well.
	check_unary<square_operation>(
		rexlib::square,
		{ element_value(2, 1), element_value(1.5, -0.5), element_value(3, 0) },
		[](auto x) { return x * x; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"abs2 computes the squared modulus of each element, producing the real "
	"equivalent type for a complex one",
	"[array_power]"
)
{
	// Every result is a small multiple of a quarter, exact in each
	// precision.
	check_unary<abs2_operation>(
		rexlib::abs2,
		{ element_value(2, 1), element_value(1.5, -0.5), element_value(3, 4) },
		squared_modulus()
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"abs2 drops the sign of each element",
	"[array_power]"
)
{
	check_unary<abs2_operation, signed_arithmetic_type_domain>(
		rexlib::abs2,
		{ element_value(-3, -4), element_value(5, -2), element_value(-6, 0) },
		squared_modulus()
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"abs2 wraps the square of an integer to its type",
	"[array_power]"
)
{
	const auto narrow = make_array(
		context,
		{ 3 },
		std::vector<std::int8_t>{ 100, -128, -12 }
	);
	const auto wide = make_array(
		context,
		{ 2 },
		std::vector<std::uint32_t>{ 65537, 4294967295 }
	);

	const auto narrow_result =
		download<std::int8_t>(rexlib::abs2(narrow, context));
	const auto wide_result =
		download<std::uint32_t>(rexlib::abs2(wide, context));

	// 10000 is 16, 16384 is 0 and 144 is -112 modulo 256.
	CHECK( narrow_result == std::vector<std::int8_t>{ 16, 0, -112 } );
	// 65537^2 is 2^32 + 2^17 + 1.
	CHECK( wide_result == std::vector<std::uint32_t>{ 131073, 1 } );
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"abs2 of a half precision complex element is rounded once",
	"[array_power]"
)
{
	using complex_half = std::complex<float16_t>;
	const auto operand = make_array(
		context,
		{ 2 },
		std::vector<complex_half>{
			complex_half(float16_t(47.0F), float16_t(41.0F)),
			complex_half(float16_t(200.0F), float16_t(200.0F))
		}
	);

	const auto result =
		download<float16_t>(rexlib::abs2(operand, context));

	// 47^2 + 41^2 is 3890, a half precision value. Each square rounded to
	// half precision, 2208 and 1681, adds up to 3888.
	REQUIRE( result.size() == 2 );
	CHECK( static_cast<float>(result[0]) == 3890.0F );
	// 80000 is beyond the largest half precision value.
	CHECK( std::isinf(static_cast<float>(result[1])) );
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"abs2 of a complex element is infinite with an infinite part and "
	"not-a-number with a part that is",
	"[array_power]"
)
{
	const auto highest = std::numeric_limits<float>::infinity();
	const auto unordered = std::numeric_limits<float>::quiet_NaN();
	const auto operand = make_array(
		context,
		{ 4 },
		std::vector<std::complex<float>>{
			{ -highest, 1.0F },
			{ 0.0F, highest },
			{ unordered, 1.0F },
			{ highest, unordered }
		}
	);

	const auto result = download<float>(rexlib::abs2(operand, context));

	REQUIRE( result.size() == 4 );
	CHECK( result[0] == highest );
	CHECK( result[1] == highest );
	CHECK( std::isnan(result[2]) );
	CHECK( std::isnan(result[3]) );
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"abs2 writes over a real input",
	"[array_power]"
)
{
	auto operand =
		make_array(context, { 3 }, std::vector<float>{ -1.5F, 2.0F, 0.0F });

	rexlib::abs2(operand, context, &operand);

	CHECK(
		download<float>(operand) == std::vector<float>{ 2.25F, 4.0F, 0.0F }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"reciprocal divides one by each element",
	"[array_power]"
)
{
	check_unary<reciprocal_operation>(
		rexlib::reciprocal,
		{ 4, 0.5, -2 },
		[](auto x) { return static_cast<decltype(x)>(1) / x; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"sqrt takes the square root of each element",
	"[array_power]"
)
{
	check_unary<sqrt_operation>(
		rexlib::sqrt,
		{ 4, 0.25, 9 },
		[](auto x) { return std::sqrt(x); }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"cbrt takes the cube root of each element",
	"[array_power]"
)
{
	check_unary<cbrt_operation>(
		rexlib::cbrt,
		{ 8, 0.125, -27 },
		[](auto x) { return std::cbrt(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"exp raises e to each element",
	"[array_power]"
)
{
	check_unary<exp_operation>(
		rexlib::exp,
		{ 1, -0.5, 2 },
		[](auto x) { return std::exp(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"exp2 raises two to each element",
	"[array_power]"
)
{
	check_unary<exp2_operation>(
		rexlib::exp2,
		{ 3, -1, 0.5 },
		[](auto x) { return std::exp2(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"expm1 raises e to each element and subtracts one",
	"[array_power]"
)
{
	check_unary<expm1_operation>(
		rexlib::expm1,
		{ 1, -0.5, 0.25 },
		[](auto x) { return std::expm1(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"log takes the natural logarithm of each element",
	"[array_power]"
)
{
	check_unary<log_operation>(
		rexlib::log,
		{ 2, 0.5, 10 },
		[](auto x) { return std::log(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"log2 takes the base two logarithm of each element",
	"[array_power]"
)
{
	check_unary<log2_operation>(
		rexlib::log2,
		{ 8, 0.5, 3 },
		[](auto x) { return std::log2(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"log10 takes the base ten logarithm of each element",
	"[array_power]"
)
{
	check_unary<log10_operation>(
		rexlib::log10,
		{ 100, 0.5, 2 },
		[](auto x) { return std::log10(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"log1p takes the natural logarithm of one plus each element",
	"[array_power]"
)
{
	check_unary<log1p_operation>(
		rexlib::log1p,
		{ 1, 0.5, 3 },
		[](auto x) { return std::log1p(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"power raises each element to the corresponding exponent",
	"[array_power]"
)
{
	// Integers are compared exactly whatever the mode, which is what makes
	// one case enough for a domain holding both them and the complex types
	// that reach this through a logarithm.
	check_binary<power_operation>(
		rexlib::power,
		{ 2, 3, 1.5 },
		{ 3, 2 },
		[](auto x, auto y) { return std::pow(x, y); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"power of an integer to a negative exponent is zero",
	"[array_power]"
)
{
	// The result lies strictly between minus one and one, so truncating it
	// into the operand type leaves nothing. NumPy raises instead, which a
	// per-element kernel cannot do.
	check_binary<power_operation, signed_integer_type_domain>(
		rexlib::power,
		{ 2, 3, 1 },
		{ -1, -2 },
		result_table({
			{ { 2, -1 }, 0 },
			{ { 3, -2 }, 0 },
			{ { 1, -1 }, 1 },
			{ { 2, -2 }, 0 },
			{ { 3, -1 }, 0 },
			{ { 1, -2 }, 1 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"power of one to a negative exponent is still one",
	"[array_power]"
)
{
	// One and minus one are the two bases whose negative powers remain
	// representable.
	check_binary<power_operation, signed_integer_type_domain>(
		rexlib::power,
		{ 1, -1 },
		{ -3, -2, -1 },
		result_table({
			{ { 1, -3 }, 1 },
			{ { -1, -2 }, 1 },
			{ { 1, -1 }, 1 },
			{ { -1, -3 }, -1 },
			{ { 1, -2 }, 1 },
			{ { -1, -1 }, -1 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"softmax of equal elements divides one among them",
	"[array_power]"
)
{
	// The overload over every axis: the operand has six elements.
	using verb_type =
		array (*)(const_array_ref, const execution_context&, array*);
	check_unary<softmax_operation>(
		static_cast<verb_type>(rexlib::softmax),
		{ 2 },
		[](auto) { return 1.0 / static_cast<double>(element_count); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"softmax divides the exponentials by their sum along each axis",
	"[array_power]"
)
{
	const std::vector<double> scores = { 1.0, -2.0, 3.5, 0.25, 3.5, -7.0 };
	const auto operand = make_array(context, { 2, 3 }, scores);
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> inner = { -1 };
	const auto along_rows = download<double>(
		rexlib::softmax(operand_ref, make_span(inner), context)
	);
	check_softmax_line(along_rows, scores, 0, 1, 3);
	check_softmax_line(along_rows, scores, 3, 1, 3);

	const std::vector<std::ptrdiff_t> outer = { 0 };
	const auto along_columns = download<double>(
		rexlib::softmax(operand_ref, make_span(outer), context)
	);
	check_softmax_line(along_columns, scores, 0, 3, 2);
	check_softmax_line(along_columns, scores, 1, 3, 2);
	check_softmax_line(along_columns, scores, 2, 3, 2);

	const auto whole = rexlib::softmax(operand_ref, context);
	CHECK( whole.get_descriptor() == operand.get_descriptor() );
	check_softmax_line(download<double>(whole), scores, 0, 1, 6);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"softmax takes its sum over axes that are not adjacent",
	"[array_power]"
)
{
	const auto scores = make_scores(2 * 3 * 4, 0.0F);
	const auto operand = make_array(context, { 2, 3, 4 }, scores);
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> axes = { 0, 2 };
	const auto result = download<float>(
		rexlib::softmax(operand_ref, make_span(axes), context)
	);

	for (std::size_t j = 0; j < 3; ++j)
	{
		std::vector<float> block;
		std::vector<float> quotients;
		for (std::size_t i = 0; i < 2; ++i)
		{
			for (std::size_t k = 0; k < 4; ++k)
			{
				block.push_back(scores[(i * 3 + j) * 4 + k]);
				quotients.push_back(result[(i * 3 + j) * 4 + k]);
			}
		}
		INFO( "block " << j );
		check_softmax_line(quotients, block, 0, 1, block.size());
	}
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"softmax does not change when a constant is added to the scores",
	"[array_power]"
)
{
	// The scores are multiples of 2^-6, the spacing of float32 at 2^17, so
	// the differences between them are the same with and without the
	// constant.
	const std::size_t row_count = 8;
	const std::size_t column_count = 2048;
	const auto low = make_scores(row_count * column_count, 0.0F);
	const auto high = make_scores(row_count * column_count, 131072.0F);
	const auto low_operand =
		make_array(context, { row_count, column_count }, low);
	const auto high_operand =
		make_array(context, { row_count, column_count }, high);

	const std::vector<std::ptrdiff_t> axes = { 1 };
	const auto low_result = download<float>(
		rexlib::softmax(low_operand, make_span(axes), context)
	);
	const auto high_result = download<float>(
		rexlib::softmax(high_operand, make_span(axes), context)
	);

	CHECK( high_result == low_result );
	for (std::size_t i = 0; i < row_count; ++i)
	{
		double total = 0.0;
		for (std::size_t j = 0; j < column_count; ++j)
		{
			total += static_cast<double>(high_result[i * column_count + j]);
		}
		INFO( "row " << i );
		CHECK_THAT( total, WithinAbs(1.0, 1.0e-6) );
	}
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"softmax stays accurate over many elements along either axis",
	"[array_power]"
)
{
	const std::size_t row_count = 96;
	const std::size_t column_count = 1500;
	const auto scores = make_scores(row_count * column_count, 100000.0F);
	const auto operand =
		make_array(context, { row_count, column_count }, scores);
	const const_array_ref operand_ref = operand;

	const std::vector<std::ptrdiff_t> inner = { 1 };
	const auto along_rows = download<float>(
		rexlib::softmax(operand_ref, make_span(inner), context)
	);
	for (std::size_t i = 0; i < row_count; ++i)
	{
		check_softmax_line(
			along_rows,
			scores,
			i * column_count,
			1,
			column_count
		);
	}

	const std::vector<std::ptrdiff_t> outer = { 0 };
	const auto along_columns = download<float>(
		rexlib::softmax(operand_ref, make_span(outer), context)
	);
	for (std::size_t j = 0; j < column_count; ++j)
	{
		check_softmax_line(along_columns, scores, j, column_count, row_count);
	}
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"softmax writes over its input",
	"[array_power]"
)
{
	const auto scores = make_scores(4 * 500, 3.0F);
	auto operand = make_array(context, { 4, 500 }, scores);
	const auto untouched = make_array(context, { 4, 500 }, scores);

	const std::vector<std::ptrdiff_t> axes = { 1 };
	const auto expected = download<float>(
		rexlib::softmax(untouched, make_span(axes), context)
	);
	rexlib::softmax(operand, make_span(axes), context, &operand);

	CHECK( download<float>(operand) == expected );
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"softmax of one element is one",
	"[array_power]"
)
{
	const std::vector<float> scores = { -3.0F, 0.0F, 2.5e30F };
	const auto operand = make_array(context, { 3, 1 }, scores);

	const std::vector<std::ptrdiff_t> axes = { 1 };
	const auto result = download<float>(
		rexlib::softmax(operand, make_span(axes), context)
	);

	CHECK( result == std::vector<float>{ 1.0F, 1.0F, 1.0F } );
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"softmax gives not-a-numbers along the axes that hold +inf or a "
	"not-a-number, or only -inf",
	"[array_power]"
)
{
	const auto highest = std::numeric_limits<float>::infinity();
	const auto unordered = std::numeric_limits<float>::quiet_NaN();
	const std::vector<float> scores = {
		-highest, 0.0F, 0.0F,
		-highest, -highest, -highest,
		1.0F, highest, 2.0F,
		unordered, 1.0F, 2.0F
	};
	const auto operand = make_array(context, { 4, 3 }, scores);

	const std::vector<std::ptrdiff_t> axes = { 1 };
	const auto result = download<float>(
		rexlib::softmax(operand, make_span(axes), context)
	);

	CHECK( result[0] == 0.0F );
	CHECK( result[1] == 0.5F );
	CHECK( result[2] == 0.5F );
	for (std::size_t i = 3; i < scores.size(); ++i)
	{
		INFO( "element " << i );
		CHECK( std::isnan(result[i]) );
	}
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"softmax of a transposed view follows its axes",
	"[array_power]"
)
{
	const std::vector<double> scores = { 1.0, -2.0, 3.5, 0.25, 3.5, -7.0 };
	auto operand = make_array(context, { 2, 3 }, scores);
	const array transposed(
		operand.share_storage(),
		array_descriptor(
			operand.get_descriptor().get_layout().transpose(),
			operand.get_descriptor().get_data_type()
		)
	);

	// Axis 0 of the view is axis 1 of the array. The result is contiguous,
	// so element (j, i) of the view is at j * 2 + i.
	const std::vector<std::ptrdiff_t> axes = { 0 };
	const auto result = rexlib::softmax(transposed, make_span(axes), context);
	const auto quotients = download<double>(result);

	CHECK(
		result.get_descriptor() ==
		make_descriptor({ 3, 2 }, numerical_type::float64)
	);
	const std::vector<double> transposed_scores =
		{ 1.0, 0.25, -2.0, 3.5, 3.5, -7.0 };
	check_softmax_line(quotients, transposed_scores, 0, 2, 3);
	check_softmax_line(quotients, transposed_scores, 1, 2, 3);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"softmax of an array without elements has none",
	"[array_power]"
)
{
	const auto operand = make_array(context, { 3, 0 }, std::vector<float>{});

	const std::vector<std::ptrdiff_t> axes = { 1 };
	const auto along_empty =
		rexlib::softmax(operand, make_span(axes), context);
	const std::vector<std::ptrdiff_t> other = { 0 };
	const auto across_empty =
		rexlib::softmax(operand, make_span(other), context);

	CHECK( along_empty.get_descriptor() == operand.get_descriptor() );
	CHECK( across_empty.get_descriptor() == operand.get_descriptor() );
}
