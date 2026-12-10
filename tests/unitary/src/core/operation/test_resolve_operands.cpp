// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <rexlib/core/operation/resolve_operands.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_names.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation_arity.hpp>
#include <rexlib/core/operation/operation_descriptor.hpp>

#include "mock/mock_operation.hpp"
#include "mock/mock_operation_signature.hpp"

#include <trompeloeil.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

using Catch::Matchers::ContainsSubstring;

// Two outputs and two inputs.
const operation_descriptor& mock_descriptor()
{
	static REXLIB_CONST_CONSTEXPR auto outputs =
		make_operand_names("result", "other_result");
	static REXLIB_CONST_CONSTEXPR auto inputs =
		make_operand_names("left", "right");
	static const operation_descriptor instance =
		make_operation_descriptor("rexlib.test", "mock", outputs, inputs);
	return instance;
}

template <std::size_t N>
bool equals(
	span<const operand_specification> actual,
	const std::array<operand_specification, N> &expected
)
{
	return std::equal(
		actual.begin(), actual.end(),
		expected.begin(), expected.end()
	);
}

// An operation with two outputs and two inputs, whose signature is the mock
// the case sets its expectations on.
class resolve_operands_fixture
{
public:
	resolve_operands_fixture()
	{
		expectations.push_back(
			NAMED_ALLOW_CALL(op, get_descriptor())
				.LR_RETURN(mock_descriptor())
		);
		expectations.push_back(
			NAMED_ALLOW_CALL(op, get_signature())
				.LR_RETURN(signature)
		);
		expectations.push_back(
			NAMED_ALLOW_CALL(signature, get_arity())
				.RETURN(operation_arity(2, 2))
		);
	}

protected:
	mock_operation op;
	mock_operation_signature signature;
	std::vector<std::unique_ptr<trompeloeil::expectation>> expectations;

	const std::array<operand_specification, 2> inputs = {
		operand_specification({ 4, 1 }, numerical_type::float32),
		operand_specification({ 5 }, numerical_type::float32),
	};
	std::array<operand_specification, 2> outputs;

	void resolve(
		const std::array<const operand_specification*, 2> &supplied
	)
	{
		resolve_operands(
			op,
			make_span(supplied),
			make_span(inputs),
			make_span(outputs)
		);
	}
};

} // anonymous namespace

TEST_CASE_METHOD(
	resolve_operands_fixture,
	"resolve_operands asks the signature only to accept outputs that are "
	"all supplied, and keeps them as given",
	"[resolve_operands]"
)
{
	const std::array<operand_specification, 2> supplied = {
		operand_specification({ 2, 3 }, numerical_type::int64),
		operand_specification({}, numerical_type::complex_float32),
	};

	// No expectation on deduce: calling it fails the test.
	REQUIRE_CALL(
		signature,
		accept(
			ANY(const operation_descriptor&),
			ANY(span<const operand_specification>),
			ANY(span<const operand_specification>)
		)
	)
		.LR_WITH(&_1 == &mock_descriptor())
		.LR_WITH(equals(_2, supplied))
		.LR_WITH(equals(_3, inputs));

	resolve({ &supplied[0], &supplied[1] });

	CHECK( outputs == supplied );
}

TEST_CASE_METHOD(
	resolve_operands_fixture,
	"resolve_operands passes on what the signature rejects",
	"[resolve_operands]"
)
{
	const std::array<operand_specification, 2> supplied;

	SECTION("an inadmissible operand")
	{
		REQUIRE_CALL(
			signature,
			accept(
				ANY(const operation_descriptor&),
				ANY(span<const operand_specification>),
				ANY(span<const operand_specification>)
			)
		)
			.THROW(std::invalid_argument("rejected"));

		CHECK_THROWS_AS(
			resolve({ &supplied[0], &supplied[1] }),
			std::invalid_argument
		);
	}

	SECTION("an axis beyond the rank")
	{
		REQUIRE_CALL(
			signature,
			deduce(
				ANY(const operation_descriptor&),
				ANY(span<operand_specification>),
				ANY(span<const operand_specification>)
			)
		)
			.THROW(std::out_of_range("rejected"));

		CHECK_THROWS_AS( resolve({ nullptr, nullptr }), std::out_of_range );
	}
}

TEST_CASE_METHOD(
	resolve_operands_fixture,
	"resolve_operands rejects operand counts the operation does not take, "
	"without handing them to the signature",
	"[resolve_operands]"
)
{
	// No expectation on accept or deduce: calling either fails the test.
	const std::array<const operand_specification*, 3> three_supplied = {
		nullptr, nullptr, nullptr
	};
	std::array<operand_specification, 3> three;

	CHECK_THROWS_WITH(
		resolve_operands(
			op,
			make_span(three_supplied),
			make_span(inputs),
			make_span(three)
		),
		ContainsSubstring("rexlib.test.mock: ")
	);
	CHECK_THROWS_AS(
		resolve_operands(
			op,
			make_span(three_supplied.data(), 2),
			make_span(three),
			make_span(outputs)
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	resolve_operands_fixture,
	"resolve_operands deduces the outputs not supplied without asking the "
	"signature to accept them",
	"[resolve_operands]"
)
{
	const std::array<operand_specification, 2> deduced = {
		operand_specification({ 4, 5 }, numerical_type::float64),
		operand_specification({ 4, 5 }, numerical_type::boolean),
	};

	// No expectation on accept: what the signature deduces it admits.
	REQUIRE_CALL(
		signature,
		deduce(
			ANY(const operation_descriptor&),
			ANY(span<operand_specification>),
			ANY(span<const operand_specification>)
		)
	)
		.LR_WITH(&_1 == &mock_descriptor())
		.LR_WITH(equals(_3, inputs))
		.WITH(_2.size() == 2)
		.LR_SIDE_EFFECT(std::copy(deduced.begin(), deduced.end(), _2.begin()));

	resolve({ nullptr, nullptr });

	CHECK( outputs == deduced );
}

TEST_CASE_METHOD(
	resolve_operands_fixture,
	"resolve_operands keeps a supplied output beside a deduced one once the "
	"signature accepts both",
	"[resolve_operands]"
)
{
	// Another shape and type than deduced: the signature decides.
	const operand_specification supplied({ 1, 4 }, numerical_type::float64);
	const operand_specification deduced({ 4 }, numerical_type::float32);

	REQUIRE_CALL(
		signature,
		deduce(
			ANY(const operation_descriptor&),
			ANY(span<operand_specification>),
			ANY(span<const operand_specification>)
		)
	)
		.LR_SIDE_EFFECT(_2[0] = deduced)
		.LR_SIDE_EFFECT(_2[1] = deduced);

	const std::array<operand_specification, 2> expected = {
		deduced, supplied
	};

	SECTION("accepted")
	{
		REQUIRE_CALL(
			signature,
			accept(
				ANY(const operation_descriptor&),
				ANY(span<const operand_specification>),
				ANY(span<const operand_specification>)
			)
		)
			.LR_WITH(equals(_2, expected))
			.LR_WITH(equals(_3, inputs));

		resolve({ nullptr, &supplied });

		CHECK( outputs == expected );
	}

	SECTION("rejected")
	{
		REQUIRE_CALL(
			signature,
			accept(
				ANY(const operation_descriptor&),
				ANY(span<const operand_specification>),
				ANY(span<const operand_specification>)
			)
		)
			.THROW(std::invalid_argument("rejected"));

		CHECK_THROWS_AS(
			resolve({ nullptr, &supplied }),
			std::invalid_argument
		);
	}
}

TEST_CASE_METHOD(
	resolve_operands_fixture,
	"resolve_operands rejects an output to deduce whose data type the "
	"inputs leave undetermined",
	"[resolve_operands]"
)
{
	REQUIRE_CALL(
		signature,
		deduce(
			ANY(const operation_descriptor&),
			ANY(span<operand_specification>),
			ANY(span<const operand_specification>)
		)
	)
		.SIDE_EFFECT(
			_2[0] = operand_specification({ 4 }, numerical_type::unknown)
		)
		.SIDE_EFFECT(
			_2[1] = operand_specification({ 4 }, numerical_type::float32)
		);

	SECTION("nothing settles it")
	{
		// No expectation on accept: nothing is supplied.
		CHECK_THROWS_WITH(
			resolve({ nullptr, nullptr }),
			ContainsSubstring("rexlib.test.mock: ") &&
				ContainsSubstring("'result'")
		);
	}

	SECTION("a supplied output settles it")
	{
		const operand_specification supplied({ 4 }, numerical_type::int8);
		REQUIRE_CALL(
			signature,
			accept(
				ANY(const operation_descriptor&),
				ANY(span<const operand_specification>),
				ANY(span<const operand_specification>)
			)
		);

		CHECK_NOTHROW( resolve({ &supplied, nullptr }) );
		CHECK( outputs[0] == supplied );
	}
}
