// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <rexlib/core/dispatch/admitted_operands.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_names.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation_arity.hpp>
#include <rexlib/core/operation/operation_descriptor.hpp>

#include "../operation/mock/mock_operation.hpp"
#include "../operation/mock/mock_operation_signature.hpp"
#include "../hardware/mock/mock_memory_resource.hpp"

#include <trompeloeil.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

using shape_type = operand_specification::shape_type;

// One output and two inputs.
const operation_descriptor& mock_descriptor()
{
	static REXLIB_CONST_CONSTEXPR auto outputs =
		make_operand_names("result");
	static REXLIB_CONST_CONSTEXPR auto inputs =
		make_operand_names("left", "right");
	static const operation_descriptor instance =
		make_operation_descriptor("rexlib.test", "mock", outputs, inputs);
	return instance;
}

operand_descriptor make_operand(
	const shape_type &extents,
	numerical_type data_type,
	const memory_resource *resource = nullptr
)
{
	return operand_descriptor(
		array_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			data_type
		),
		resource
	);
}

template <typename T, std::size_t N>
bool equals(span<const T> actual, const std::array<T, N> &expected)
{
	return std::equal(
		actual.begin(), actual.end(),
		expected.begin(), expected.end()
	);
}

// An operation with one output and two inputs, whose signature is the mock
// the case sets its expectations on.
class admitted_operands_fixture
{
public:
	admitted_operands_fixture()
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
				.RETURN(operation_arity(1, 2))
		);
	}

protected:
	mock_operation op;
	mock_operation_signature signature;
	mock_memory_resource resource;
	std::vector<std::unique_ptr<trompeloeil::expectation>> expectations;
};

} // anonymous namespace

TEST_CASE_METHOD(
	admitted_operands_fixture,
	"admitted_operands::admit hands the signature the shape and data type of "
	"every operand and keeps the descriptors as given",
	"[admitted_operands]"
)
{
	const std::array<operand_descriptor, 1> outputs = {
		make_operand({ 2, 3 }, numerical_type::int64, &resource),
	};
	const std::array<operand_descriptor, 2> inputs = {
		make_operand({ 2, 3 }, numerical_type::float32, &resource),
		make_operand({}, numerical_type::complex_float32),
	};

	const std::array<operand_specification, 1> expected_outputs = {
		operand_specification({ 2, 3 }, numerical_type::int64),
	};
	const std::array<operand_specification, 2> expected_inputs = {
		operand_specification({ 2, 3 }, numerical_type::float32),
		operand_specification({}, numerical_type::complex_float32),
	};

	REQUIRE_CALL(
		signature,
		accept(
			ANY(const operation_descriptor&),
			ANY(span<const operand_specification>),
			ANY(span<const operand_specification>)
		)
	)
		.LR_WITH(&_1 == &mock_descriptor())
		.LR_WITH(equals(_2, expected_outputs))
		.LR_WITH(equals(_3, expected_inputs));

	const auto operands = admitted_operands::admit(
		op,
		make_span(outputs),
		make_span(inputs)
	);

	CHECK( equals(operands.get_outputs(), outputs) );
	CHECK( equals(operands.get_inputs(), inputs) );
}

TEST_CASE_METHOD(
	admitted_operands_fixture,
	"admitted_operands::admit passes on what the signature rejects",
	"[admitted_operands]"
)
{
	const std::array<operand_descriptor, 1> outputs;
	const std::array<operand_descriptor, 2> inputs;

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
			admitted_operands::admit(op, make_span(outputs), make_span(inputs)),
			std::invalid_argument
		);
	}

	SECTION("an axis beyond the rank")
	{
		REQUIRE_CALL(
			signature,
			accept(
				ANY(const operation_descriptor&),
				ANY(span<const operand_specification>),
				ANY(span<const operand_specification>)
			)
		)
			.THROW(std::out_of_range("rejected"));

		CHECK_THROWS_AS(
			admitted_operands::admit(op, make_span(outputs), make_span(inputs)),
			std::out_of_range
		);
	}
}

TEST_CASE_METHOD(
	admitted_operands_fixture,
	"admitted_operands rejects operand counts the operation does not take, "
	"without handing them to the signature",
	"[admitted_operands]"
)
{
	using Catch::Matchers::ContainsSubstring;

	// No expectation on accept or deduce: calling either fails the test.
	const std::array<operand_descriptor, 2> two;
	const std::array<operand_descriptor, 3> three;
	const std::array<const operand_descriptor*, 2> two_supplied = {
		nullptr, nullptr
	};

	CHECK_THROWS_WITH(
		admitted_operands::admit(op, make_span(two), make_span(two)),
		ContainsSubstring("rexlib.test.mock: ")
	);
	CHECK_THROWS_AS(
		admitted_operands::admit(
			op,
			make_span(two.data(), 1),
			make_span(three)
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		admitted_operands::deduce(
			op,
			make_span(two_supplied),
			make_span(two),
			&resource
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	admitted_operands_fixture,
	"admitted_operands::deduce makes an output it deduces contiguous, in the "
	"memory given, without asking the signature to accept it",
	"[admitted_operands]"
)
{
	const std::array<operand_descriptor, 2> inputs = {
		make_operand({ 4, 1 }, numerical_type::float32, &resource),
		make_operand({ 5 }, numerical_type::float32, &resource),
	};
	const std::array<const operand_descriptor*, 1> supplied = { nullptr };

	// No expectation on accept: what the signature deduces it admits.
	REQUIRE_CALL(
		signature,
		deduce(
			ANY(const operation_descriptor&),
			ANY(span<operand_specification>),
			ANY(span<const operand_specification>)
		)
	)
		.WITH(_2.size() == 1 && _3.size() == 2)
		.SIDE_EFFECT(
			_2[0] = operand_specification({ 4, 5 }, numerical_type::float64)
		);

	const auto operands = admitted_operands::deduce(
		op,
		make_span(supplied),
		make_span(inputs),
		&resource
	);

	const std::array<operand_descriptor, 1> expected = {
		make_operand({ 4, 5 }, numerical_type::float64, &resource),
	};
	CHECK( equals(operands.get_outputs(), expected) );
	CHECK( equals(operands.get_inputs(), inputs) );
}

TEST_CASE_METHOD(
	admitted_operands_fixture,
	"admitted_operands::deduce keeps a supplied output as given once the "
	"signature accepts it",
	"[admitted_operands]"
)
{
	const std::array<operand_descriptor, 2> inputs = {
		make_operand({ 4 }, numerical_type::float32),
		make_operand({ 4 }, numerical_type::float32),
	};
	// Another shape and type than deduced: the signature decides.
	const auto output = make_operand({ 1, 4 }, numerical_type::float64);
	const std::array<const operand_descriptor*, 1> supplied = { &output };

	REQUIRE_CALL(
		signature,
		deduce(
			ANY(const operation_descriptor&),
			ANY(span<operand_specification>),
			ANY(span<const operand_specification>)
		)
	)
		.SIDE_EFFECT(
			_2[0] = operand_specification({ 4 }, numerical_type::float32)
		);

	SECTION("accepted")
	{
		const std::array<operand_specification, 1> expected_outputs = {
			operand_specification({ 1, 4 }, numerical_type::float64),
		};
		REQUIRE_CALL(
			signature,
			accept(
				ANY(const operation_descriptor&),
				ANY(span<const operand_specification>),
				ANY(span<const operand_specification>)
			)
		)
			.LR_WITH(equals(_2, expected_outputs))
			.WITH(_3.size() == 2);

		const auto operands = admitted_operands::deduce(
			op,
			make_span(supplied),
			make_span(inputs),
			&resource
		);

		const std::array<operand_descriptor, 1> expected = { output };
		CHECK( equals(operands.get_outputs(), expected) );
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
			admitted_operands::deduce(
				op,
				make_span(supplied),
				make_span(inputs),
				&resource
			),
			std::invalid_argument
		);
	}
}

TEST_CASE_METHOD(
	admitted_operands_fixture,
	"admitted_operands::deduce rejects an output to deduce whose data type "
	"the inputs leave undetermined",
	"[admitted_operands]"
)
{
	using Catch::Matchers::ContainsSubstring;

	const std::array<operand_descriptor, 2> inputs = {
		make_operand({ 4 }, numerical_type::float32),
		make_operand({ 4 }, numerical_type::float32),
	};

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
		);

	SECTION("nothing settles it")
	{
		const std::array<const operand_descriptor*, 1> supplied = {
			nullptr
		};

		CHECK_THROWS_WITH(
			admitted_operands::deduce(
				op,
				make_span(supplied),
				make_span(inputs),
				&resource
			),
			ContainsSubstring("rexlib.test.mock: ") &&
				ContainsSubstring("'result'")
		);
	}

	SECTION("a supplied output settles it")
	{
		const auto output = make_operand({ 4 }, numerical_type::int8);
		const std::array<const operand_descriptor*, 1> supplied = {
			&output
		};
		REQUIRE_CALL(
			signature,
			accept(
				ANY(const operation_descriptor&),
				ANY(span<const operand_specification>),
				ANY(span<const operand_specification>)
			)
		);

		CHECK_NOTHROW(
			admitted_operands::deduce(
				op,
				make_span(supplied),
				make_span(inputs),
				&resource
			)
		);
	}
}

TEST_CASE_METHOD(
	admitted_operands_fixture,
	"admitted_operands::is_admitted_by tells the admitting operation from "
	"another instance",
	"[admitted_operands]"
)
{
	const std::array<operand_descriptor, 1> outputs;
	const std::array<operand_descriptor, 2> inputs;
	REQUIRE_CALL(
		signature,
		accept(
			ANY(const operation_descriptor&),
			ANY(span<const operand_specification>),
			ANY(span<const operand_specification>)
		)
	);

	const auto operands = admitted_operands::admit(
		op,
		make_span(outputs),
		make_span(inputs)
	);
	const mock_operation other;

	CHECK( operands.is_admitted_by(op) );
	CHECK_FALSE( operands.is_admitted_by(other) );
}
