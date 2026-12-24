// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/arithmetic.hpp>

#include "../fixtures/elementwise_verb_fixture.hpp"

#include <rexlib/ops/arithmetic/abs_operation.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>
#include <rexlib/ops/arithmetic/divide_operation.hpp>
#include <rexlib/ops/arithmetic/divmod_operation.hpp>
#include <rexlib/ops/arithmetic/floor_divide_operation.hpp>
#include <rexlib/ops/arithmetic/modulo_operation.hpp>
#include <rexlib/ops/arithmetic/multiply_operation.hpp>
#include <rexlib/ops/arithmetic/negate_operation.hpp>
#include <rexlib/ops/arithmetic/sign_operation.hpp>
#include <rexlib/ops/arithmetic/subtract_operation.hpp>

#include <rexlib/functional/creation.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>

#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::comparison_mode;
using rexlib::test::element_value;
using rexlib::test::result_table;
using rexlib::test::elementwise_verb_fixture;
using rexlib::test::operation_alternative;

namespace
{

// The fixture as Catch2 takes it for a case over several element types.
template <typename T>
class typed_elementwise_verb_fixture : public elementwise_verb_fixture
{
};

} // anonymous namespace

// Each case below sweeps every numerical type, running the verb for the
// types the operation's rule admits and requiring a rejection for the rest.
// Neither set is written down here: both come from the operation itself.
//
// A reference is spelled as the C++ operator when the operation is that
// operator, and as a table of written results when the operation
// deliberately departs from it, so that a divergence like the sign of a
// modulo is asserted against values rather than against a second copy of
// the kernel.

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"add computes the element-wise sum of two arrays",
	"[array_arithmetic]"
)
{
	// Booleans reach the kernel's disjunction and characters its integral
	// promotion, both of which agree with the sum written here.
	check_binary<add_operation>(
		add,
		{ element_value(2, 1), element_value(0.5, -1), element_value(3, 0) },
		{ element_value(3, 2), element_value(1.25, 0.5) },
		[](auto x, auto y) { return x + y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"subtract computes the element-wise difference of two arrays",
	"[array_arithmetic]"
)
{
	check_binary<subtract_operation>(
		subtract,
		{ element_value(5, 2), element_value(7.5, 1), element_value(4, -3) },
		{ element_value(2, 1), element_value(3, 0.5) },
		[](auto x, auto y) { return x - y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"multiply computes the element-wise product of two arrays",
	"[array_arithmetic]"
)
{
	check_binary<multiply_operation>(
		multiply,
		{ element_value(2, 1), element_value(1.5, 0), element_value(3, -1) },
		{ element_value(3, 2), element_value(0.5, 1) },
		[](auto x, auto y) { return x * y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"multiply scales each part of a complex array by a real one, in either "
	"order",
	"[array_arithmetic]"
)
{
	const std::vector<element_value> scaled = {
		element_value(2, 1), element_value(1.5, 0), element_value(3, -1)
	};
	const std::vector<element_value> scales = { 3, -0.5 };
	const auto scale = [](auto z, auto factor)
	{
		return decltype(z)(z.real() * factor, z.imag() * factor);
	};

	check_binary<
		operation_alternative<multiply_operation, 1>,
		complex_type_domain
	>(multiply, scaled, scales, scale);
	check_binary<
		operation_alternative<multiply_operation, 2>,
		floating_point_type_domain
	>(
		multiply,
		scales,
		scaled,
		[scale](auto factor, auto z) { return scale(z, factor); }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"divide divides each part of a complex array by a real one",
	"[array_arithmetic]"
)
{
	check_binary<
		operation_alternative<divide_operation, 1>,
		complex_type_domain
	>(
		divide,
		{ element_value(8, 4), element_value(6, -2), element_value(1, 3) },
		{ 2, -4 },
		[](auto z, auto divisor)
		{
			return decltype(z)(z.real() / divisor, z.imag() / divisor);
		}
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"scaling a complex array keeps a finite part beside an infinite one",
	"[array_arithmetic]"
)
{
	using complex_type = std::complex<float>;
	const auto infinity = std::numeric_limits<double>::infinity();
	const auto z = make_operand<complex_type>(element_value(infinity, 1));
	const auto two = make_operand<float>(2);

	const auto real_infinity = std::numeric_limits<float>::infinity();
	const complex_type product(real_infinity, 2.0f);
	const complex_type quotient(real_infinity, 0.5f);
	const auto scaled =
		download<complex_type>(multiply(z, two, context));
	const auto scaled_from_left =
		download<complex_type>(multiply(two, z, context));
	const auto divided =
		download<complex_type>(divide(z, two, context));

	CHECK( scaled == std::vector<complex_type>(6, product) );
	CHECK( scaled_from_left == std::vector<complex_type>(6, product) );
	CHECK( divided == std::vector<complex_type>(6, quotient) );
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"a complex array is scaled in place by a real one",
	"[array_arithmetic]"
)
{
	using complex_type = std::complex<float>;
	auto z = make_operand<complex_type>(element_value(3, 4));
	const auto two = make_operand<float>(2);

	multiply(z, two, context, &z);
	CHECK(
		download<complex_type>(z) ==
		std::vector<complex_type>(6, complex_type(6.0f, 8.0f))
	);
	divide(z, two, context, &z);
	CHECK(
		download<complex_type>(z) ==
		std::vector<complex_type>(6, complex_type(3.0f, 4.0f))
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"multiply and divide reject a complex array and a real one of another "
	"precision, an output that is not complex, and a complex divisor of a "
	"real array",
	"[array_arithmetic]"
)
{
	const auto z = make_operand<std::complex<float>>(element_value(3, 4));
	const auto single = make_operand<float>(2);
	const auto twice = make_operand<double>(2);
	const auto whole = make_operand<std::int32_t>(2);
	auto real_output = make_operand<float>(0);

	CHECK_THROWS_AS( multiply(z, twice, context), std::invalid_argument );
	CHECK_THROWS_AS( multiply(twice, z, context), std::invalid_argument );
	CHECK_THROWS_AS( multiply(z, whole, context), std::invalid_argument );
	CHECK_THROWS_AS( divide(z, twice, context), std::invalid_argument );
	CHECK_THROWS_AS( divide(single, z, context), std::invalid_argument );
	CHECK_THROWS_AS(
		multiply(z, single, context, &real_output),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		divide(z, single, context, &real_output),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"divide computes the element-wise quotient of two arrays",
	"[array_arithmetic]"
)
{
	// Operands chosen so the quotient is exact for every admitted type,
	// integer division included. Dividing by a real-valued complex number
	// keeps the complex case just as simple.
	check_binary<divide_operation>(
		divide,
		{ element_value(8, 4), element_value(6, -2), element_value(12, 6) },
		{ element_value(2, 0), element_value(1, 0) },
		[](auto x, auto y) { return x / y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"divide gives a fractional result for floating point arrays, "
	"unlike integer division",
	"[array_arithmetic]"
)
{
	check_binary<divide_operation, floating_point_type_domain>(
		divide,
		{ 9, -3, 7 },
		{ 2, 4 },
		[](auto x, auto y) { return x / y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"modulo computes the element-wise modulo of two arrays",
	"[array_arithmetic]"
)
{
	check_binary<modulo_operation>(
		modulo,
		{ 7, 8, 5 },
		{ 3, 5 },
		result_table({
			{ { 7, 3 }, 1 },
			{ { 8, 5 }, 3 },
			{ { 5, 3 }, 2 },
			{ { 7, 5 }, 2 },
			{ { 8, 3 }, 2 },
			{ { 5, 5 }, 0 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"modulo result takes the sign of the divisor for a negative dividend, "
	"unlike C's modulo",
	"[array_arithmetic]"
)
{
	// Restricted to the types that can hold a negative dividend at all.
	// Complex types are in that domain but not in modulo's, so this still
	// requires them to be rejected.
	check_binary<modulo_operation, signed_arithmetic_type_domain>(
		modulo,
		{ -7, -8, -1 },
		{ 3, 5 },
		result_table({
			{ { -7, 3 }, 2 },
			{ { -8, 5 }, 2 },
			{ { -1, 3 }, 2 },
			{ { -7, 5 }, 3 },
			{ { -8, 3 }, 1 },
			{ { -1, 5 }, 4 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"modulo result takes the sign of the divisor for a negative divisor, "
	"unlike C's modulo",
	"[array_arithmetic]"
)
{
	check_binary<modulo_operation, signed_arithmetic_type_domain>(
		modulo,
		{ 7, 8, 1 },
		{ -3, -5 },
		result_table({
			{ { 7, -3 }, -2 },
			{ { 8, -5 }, -2 },
			{ { 1, -3 }, -2 },
			{ { 7, -5 }, -3 },
			{ { 8, -3 }, -1 },
			{ { 1, -5 }, -4 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"floor_divide computes the element-wise quotient rounded down",
	"[array_arithmetic]"
)
{
	check_binary<floor_divide_operation>(
		floor_divide,
		{ 7, 8, 5 },
		{ 3, 5 },
		result_table({
			{ { 7, 3 }, 2 },
			{ { 8, 5 }, 1 },
			{ { 5, 3 }, 1 },
			{ { 7, 5 }, 1 },
			{ { 8, 3 }, 2 },
			{ { 5, 5 }, 1 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"floor_divide rounds towards negative infinity, unlike C's division",
	"[array_arithmetic]"
)
{
	// C truncates -7 / 3 to -2. Rounding down gives -3, which is what
	// keeps floor_divide and modulo the two halves of one division.
	check_binary<floor_divide_operation, signed_arithmetic_type_domain>(
		floor_divide,
		{ -7, -8, -1 },
		{ 3, 5 },
		result_table({
			{ { -7, 3 }, -3 },
			{ { -8, 5 }, -2 },
			{ { -1, 3 }, -1 },
			{ { -7, 5 }, -2 },
			{ { -8, 3 }, -3 },
			{ { -1, 5 }, -1 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"divmod computes the quotient and the remainder of one division",
	"[array_arithmetic]"
)
{
	// The pair satisfies quotient * divisor + remainder == dividend, which
	// C's truncating division would break for a negative dividend.
	check_binary_pair<divmod_operation, signed_arithmetic_type_domain>(
		divmod,
		{ -7, -8, -1 },
		{ 3, 5 },
		result_table({
			{ { -7, 3 }, -3 },
			{ { -8, 5 }, -2 },
			{ { -1, 3 }, -1 },
			{ { -7, 5 }, -2 },
			{ { -8, 3 }, -3 },
			{ { -1, 5 }, -1 }
		}),
		result_table({
			{ { -7, 3 }, 2 },
			{ { -8, 5 }, 2 },
			{ { -1, 3 }, 2 },
			{ { -7, 5 }, 3 },
			{ { -8, 3 }, 1 },
			{ { -1, 5 }, 4 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"divmod computes both results when its outputs are its inputs",
	"[array_arithmetic]"
)
{
	// Each result is written over an operand the other result is computed
	// from, so both operands have to be read before either is written.
	const auto descriptor = make_descriptor({ 2, 3 });

	auto x = full(
		descriptor, memory_resource_affinity::device,
		scalar_value(-7.0f), context
	);
	auto y = full(
		descriptor, memory_resource_affinity::device,
		scalar_value(3.0f), context
	);

	divmod(x, y, context, &x, &y);

	for (const auto value : download<float>(x))
	{
		CHECK( value == -3.0f );
	}
	for (const auto value : download<float>(y))
	{
		CHECK( value == 2.0f );
	}
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"sign reports the sign of each element",
	"[array_arithmetic]"
)
{
	// A negative real, and a complex number lying along the negative real
	// axis, both report the same unit magnitude.
	check_unary<sign_operation, signed_arithmetic_type_domain>(
		sign,
		{ -3, 2, -7 },
		result_table({
			{ { -3 }, -1 },
			{ { 2 }, 1 },
			{ { -7 }, -1 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"sign is zero for a zero element",
	"[array_arithmetic]"
)
{
	check_unary<sign_operation>(
		sign,
		{ 0, -0.0 },
		result_table({
			{ { 0 }, 0 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"sign of a complex element is the unit vector along it",
	"[array_arithmetic]"
)
{
	// A Pythagorean pair again, so dividing by the magnitude is exact.
	check_unary<sign_operation, complex_type_domain>(
		sign,
		{ element_value(3, 4), element_value(-6, 8), element_value(5, -12) },
		[](auto x) { return x / std::abs(x); }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"negate computes the element-wise negation of an array",
	"[array_arithmetic]"
)
{
	check_unary<negate_operation>(
		negate,
		{ element_value(2, 1), element_value(5, -0.5), element_value(0, 4) },
		[](auto x) { return -x; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"abs computes the element-wise absolute value of a signed array, "
	"producing the real equivalent type for a complex one",
	"[array_arithmetic]"
)
{
	// The parts are a Pythagorean pair, so the magnitude of the complex
	// case is exact in every precision.
	check_unary<abs_operation, signed_arithmetic_type_domain>(
		rexlib::abs,
		{ element_value(-3, -4), element_value(5, 12), element_value(-6, 8) },
		[](auto x) { using std::abs; return abs(x); }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"abs is the identity for an unsigned array",
	"[array_arithmetic]"
)
{
	check_unary<abs_operation, unsigned_integer_type_domain>(
		rexlib::abs,
		{ 3, 0, 7 },
		[](auto x) { return x; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"an elementwise verb reuses the storage of the provided output array",
	"[array_arithmetic]"
)
{
	// Output reuse belongs to the builder rather than to any one kernel,
	// so it is asserted once here instead of for every verb.
	const auto descriptor = make_descriptor({ 2, 3 });

	auto x = full(
		descriptor, memory_resource_affinity::device,
		scalar_value(2.0f), context
	);
	auto y = full(
		descriptor, memory_resource_affinity::device,
		scalar_value(3.0f), context
	);
	const_array_ref x_ref = x;
	const_array_ref y_ref = y;

	auto out = zeros(descriptor, memory_resource_affinity::device, context);
	const auto *out_storage = out.get_storage();

	const auto result = add(x_ref, y_ref, context, &out);

	CHECK( result.get_storage() == out_storage );
	for (const auto value : download<float>(result))
	{
		CHECK( value == 5.0f );
	}
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"the quotients and the remainder of an integer divided by zero are zero",
	"[array_arithmetic]"
)
{
	const auto zero = [](auto, auto) { return 0; };

	check_binary<divide_operation, integral_type_domain>(
		divide, { 7, 1, 0 }, { 0 }, zero
	);
	check_binary<floor_divide_operation, integral_type_domain>(
		floor_divide, { 7, 1, 0 }, { 0 }, zero
	);
	check_binary<modulo_operation, integral_type_domain>(
		modulo, { 7, 1, 0 }, { 0 }, zero
	);
	check_binary_pair<divmod_operation, integral_type_domain>(
		divmod, { 7, 1, 0 }, { 0 }, zero, zero
	);
}

TEMPLATE_TEST_CASE_METHOD(
	typed_elementwise_verb_fixture,
	"the lowest integer divided by minus one wraps to itself, and its "
	"remainder is zero",
	"[array_arithmetic]",
	std::int8_t,
	std::int16_t,
	std::int32_t,
	std::int64_t
)
{
	const auto lowest = std::numeric_limits<TestType>::lowest();
	const auto x = this->template make_operand<TestType>(
		static_cast<double>(lowest)
	);
	const auto y = this->template make_operand<TestType>(-1);

	for (const auto &quotient : {
		divide(x, y, this->context),
		floor_divide(x, y, this->context),
		divmod(x, y, this->context).first
	})
	{
		for (const auto value : this->template download<TestType>(quotient))
		{
			CHECK( value == lowest );
		}
	}

	for (const auto &remainder : {
		modulo(x, y, this->context),
		divmod(x, y, this->context).second
	})
	{
		for (const auto value : this->template download<TestType>(remainder))
		{
			CHECK( value == 0 );
		}
	}
}
