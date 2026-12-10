// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/dispatch/program_service.hpp>

#include <rexlib/core/dispatch/output_placement.hpp>
#include <rexlib/core/exceptions/unsupported_operation_error.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_names.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation_arity.hpp>
#include <rexlib/core/operation/operation_descriptor.hpp>

#include "../operation/mock/mock_operation.hpp"
#include "../operation/mock/mock_operation_signature.hpp"
#include "mock/mock_program_builder.hpp"
#include "../hardware/mock/mock_program.hpp"
#include "../hardware/mock/mock_command_queue.hpp"

#include <trompeloeil.hpp>

#include <algorithm>
#include <array>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

struct mock_operation_a
	: mock_operation
{
	~mock_operation_a() override = default;
};

struct mock_operation_b
	: mock_operation
{
	~mock_operation_b() override = default;
};

// The operation the tests build for: two outputs and four inputs, as the
// operand descriptors they pass.
const operation_descriptor& mock_descriptor()
{
	static REXLIB_CONST_CONSTEXPR auto outputs =
		make_operand_names("first", "second");
	static REXLIB_CONST_CONSTEXPR auto inputs =
		make_operand_names("a", "b", "c", "d");
	static const operation_descriptor instance =
		make_operation_descriptor("rexlib.test", "mock", outputs, inputs);
	return instance;
}

// A signature of @p op that takes two outputs and four inputs, and accepts
// whatever it is given, for as long as it lives.
class accepting_signature
{
public:
	explicit accepting_signature(const mock_operation &op)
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
				.RETURN(operation_arity(2, 4))
		);
		expectations.push_back(
			NAMED_ALLOW_CALL(
				signature,
				accept(
					ANY(const operation_descriptor&),
					ANY(span<const operand_specification>),
					ANY(span<const operand_specification>)
				)
			)
		);
	}

	mock_operation_signature signature;

private:
	std::vector<std::unique_ptr<trompeloeil::expectation>> expectations;
};

class mock_output_placement final
	: public output_placement
{
public:
	MAKE_CONST_MOCK2(
		place,
		operand_descriptor(std::size_t, const operand_specification&),
		override
	);
};

operand_descriptor make_operand(
	std::vector<std::size_t> extents,
	numerical_type data_type
)
{
	return operand_descriptor(
		array_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			data_type
		)
	);
}

} // anonymous namespace

TEST_CASE(
	"program_service::register_builder accepts a valid builder",
	"[program_service]"
)
{
	program_service programs;
	auto builder = std::make_unique<mock_program_builder>();

	REQUIRE_CALL(*builder, get_operation_id())
		.RETURN(operation_id::of<mock_program_builder>());

	REQUIRE( programs.register_builder(std::move(builder)) );
}

TEST_CASE(
	"program_service::register_builder rejects a null builder",
	"[program_service]"
)
{
	program_service programs;
	CHECK_FALSE( programs.register_builder(nullptr) );
}

TEST_CASE(
	"program_service::register_builder accepts multiple builders "
	"for the same operation",
	"[program_service]"
)
{
	program_service programs;
	auto builder1 = std::make_unique<mock_program_builder>();
	auto builder2 = std::make_unique<mock_program_builder>();

	REQUIRE_CALL(*builder1, get_operation_id())
		.RETURN(operation_id::of<mock_program_builder>());
	REQUIRE_CALL(*builder2, get_operation_id())
		.RETURN(operation_id::of<mock_program_builder>());

	REQUIRE( programs.register_builder(std::move(builder1)) );
	REQUIRE( programs.register_builder(std::move(builder2)) );
}

TEST_CASE(
	"program_service::build dispatches to the builder with the "
	"highest suitability",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const std::array<operand_descriptor, 2> output_descriptors;
	const std::array<operand_descriptor, 4> input_descriptors;
	mock_command_queue queue;
	const accepting_signature accepting(op);

	auto builder1 = std::make_unique<mock_program_builder>();
	auto builder2 = std::make_unique<mock_program_builder>();
	const auto prog = std::make_shared<mock_program>();

	REQUIRE_CALL(*builder1, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder1,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.RETURN(backend_priority::fallback);

	REQUIRE_CALL(*builder2, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder2,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.RETURN(backend_priority::normal);
	REQUIRE_CALL(
		*builder2,
		build(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&),
			ANY(program_cache*)
		)
	)
		.RETURN(prog);

	REQUIRE( programs.register_builder(std::move(builder1)) );
	REQUIRE( programs.register_builder(std::move(builder2)) );

	CHECK(
		programs.build(
			op,
			make_span(output_descriptors),
			make_span(input_descriptors),
			queue
		) == prog
	);
}

TEST_CASE(
	"program_service::build filters builders by operation id",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const std::array<operand_descriptor, 2> output_descriptors;
	const std::array<operand_descriptor, 4> input_descriptors;
	mock_command_queue queue;
	const accepting_signature accepting(op);

	auto builder_a = std::make_unique<mock_program_builder>();
	auto builder_b = std::make_unique<mock_program_builder>();
	const auto prog = std::make_shared<mock_program>();

	REQUIRE_CALL(*builder_a, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder_a,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.RETURN(backend_priority::normal);
	REQUIRE_CALL(
		*builder_a,
		build(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&),
			ANY(program_cache*)
		)
	)
		.RETURN(prog);

	// Registered for a different op id: must not be consulted.
	REQUIRE_CALL(*builder_b, get_operation_id())
		.RETURN(operation_id::of<mock_operation_b>());

	REQUIRE( programs.register_builder(std::move(builder_a)) );
	REQUIRE( programs.register_builder(std::move(builder_b)) );

	CHECK(
		programs.build(
			op,
			make_span(output_descriptors),
			make_span(input_descriptors),
			queue
		) == prog
	);
}

TEST_CASE(
	"program_service::build forwards a null cache by default",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const std::array<operand_descriptor, 2> output_descriptors;
	const std::array<operand_descriptor, 4> input_descriptors;
	mock_command_queue queue;
	const accepting_signature accepting(op);

	auto builder = std::make_unique<mock_program_builder>();
	const auto prog = std::make_shared<mock_program>();

	REQUIRE_CALL(*builder, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.RETURN(backend_priority::normal);
	REQUIRE_CALL(
		*builder,
		build(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&),
			ANY(program_cache*)
		)
	)
		.LR_WITH(_5 == nullptr)
		.RETURN(prog);

	REQUIRE( programs.register_builder(std::move(builder)) );

	CHECK(
		programs.build(
			op,
			make_span(output_descriptors),
			make_span(input_descriptors),
			queue
		) == prog
	);
}

TEST_CASE(
	"program_service::build forwards the cache pointer to the "
	"selected builder",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const std::array<operand_descriptor, 2> output_descriptors;
	const std::array<operand_descriptor, 4> input_descriptors;
	program_cache cache(4);
	mock_command_queue queue;
	const accepting_signature accepting(op);

	auto builder = std::make_unique<mock_program_builder>();
	const auto prog = std::make_shared<mock_program>();

	REQUIRE_CALL(*builder, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.RETURN(backend_priority::normal);
	REQUIRE_CALL(
		*builder,
		build(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&),
			ANY(program_cache*)
		)
	)
		.LR_WITH(_5 == &cache)
		.RETURN(prog);

	REQUIRE( programs.register_builder(std::move(builder)) );

	CHECK(
		programs.build(
			op,
			make_span(output_descriptors),
			make_span(input_descriptors),
			queue,
			&cache
		) == prog
	);
}

TEST_CASE(
	"program_service::build throws when no builder handles the "
	"operation",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_b op;
	const std::array<operand_descriptor, 2> output_descriptors;
	const std::array<operand_descriptor, 4> input_descriptors;
	mock_command_queue queue;
	const accepting_signature accepting(op);

	auto builder = std::make_unique<mock_program_builder>();
	REQUIRE_CALL(*builder, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());

	REQUIRE( programs.register_builder(std::move(builder)) );

	CHECK_THROWS_AS(
		programs.build(
			op,
			make_span(output_descriptors),
			make_span(input_descriptors),
			queue
		),
		unsupported_operation_error
	);
}

TEST_CASE(
	"program_service::build throws when every candidate reports "
	"unsupported",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const std::array<operand_descriptor, 2> output_descriptors;
	const std::array<operand_descriptor, 4> input_descriptors;
	mock_command_queue queue;
	const accepting_signature accepting(op);

	auto builder1 = std::make_unique<mock_program_builder>();
	auto builder2 = std::make_unique<mock_program_builder>();

	REQUIRE_CALL(*builder1, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder1,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.RETURN(backend_priority::unsupported);

	REQUIRE_CALL(*builder2, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder2,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.RETURN(backend_priority::unsupported);

	REQUIRE( programs.register_builder(std::move(builder1)) );
	REQUIRE( programs.register_builder(std::move(builder2)) );

	CHECK_THROWS_AS(
		programs.build(
			op,
			make_span(output_descriptors),
			make_span(input_descriptors),
			queue
		),
		unsupported_operation_error
	);
}

TEST_CASE(
	"program_service::build hands the builders the operands the signature "
	"accepts",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const std::array<operand_descriptor, 2> output_descriptors = {
		make_operand({ 2, 3 }, numerical_type::float32),
		make_operand({ 3 }, numerical_type::int64),
	};
	const std::array<operand_descriptor, 4> input_descriptors = {
		make_operand({ 2, 3 }, numerical_type::float32),
		make_operand({ 1, 3 }, numerical_type::float32),
		make_operand({}, numerical_type::complex_float32),
		make_operand({ 0 }, numerical_type::uint8),
	};
	mock_command_queue queue;
	const accepting_signature accepting(op);

	const auto same_operands = [&output_descriptors, &input_descriptors](
		span<const operand_descriptor> outputs,
		span<const operand_descriptor> inputs
	)
	{
		return
			std::equal(
				outputs.begin(), outputs.end(),
				output_descriptors.begin(), output_descriptors.end()
			) &&
			std::equal(
				inputs.begin(), inputs.end(),
				input_descriptors.begin(), input_descriptors.end()
			);
	};

	auto builder = std::make_unique<mock_program_builder>();
	const auto prog = std::make_shared<mock_program>();
	REQUIRE_CALL(*builder, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.LR_WITH(&_1 == &op)
		.LR_WITH(same_operands(_2, _3))
		.RETURN(backend_priority::normal);
	REQUIRE_CALL(
		*builder,
		build(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&),
			ANY(program_cache*)
		)
	)
		.LR_WITH(&_1 == &op)
		.LR_WITH(same_operands(_2, _3))
		.RETURN(prog);

	REQUIRE( programs.register_builder(std::move(builder)) );

	CHECK(
		programs.build(
			op,
			make_span(output_descriptors),
			make_span(input_descriptors),
			queue
		) == prog
	);
}

TEST_CASE(
	"program_service::build asks no builder for operands the signature "
	"rejects",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const std::array<operand_descriptor, 2> output_descriptors;
	const std::array<operand_descriptor, 4> input_descriptors;
	mock_command_queue queue;
	const mock_operation_signature signature;
	ALLOW_CALL(op, get_descriptor())
		.LR_RETURN(mock_descriptor());
	ALLOW_CALL(op, get_signature())
		.LR_RETURN(signature);
	ALLOW_CALL(signature, get_arity())
		.RETURN(operation_arity(2, 4));
	REQUIRE_CALL(
		signature,
		accept(
			ANY(const operation_descriptor&),
			ANY(span<const operand_specification>),
			ANY(span<const operand_specification>)
		)
	)
		.THROW(std::invalid_argument("rejected"));

	SECTION("with a builder for the operation")
	{
		// No expectation on get_suitability or build: calling either fails
		// the test.
		auto builder = std::make_unique<mock_program_builder>();
		REQUIRE_CALL(*builder, get_operation_id())
			.RETURN(operation_id::of<mock_operation_a>());
		REQUIRE( programs.register_builder(std::move(builder)) );

		CHECK_THROWS_AS(
			programs.build(
				op,
				make_span(output_descriptors),
				make_span(input_descriptors),
				queue
			),
			std::invalid_argument
		);
	}

	SECTION("without one")
	{
		// The same error, not unsupported_operation_error.
		CHECK_THROWS_AS(
			programs.build(
				op,
				make_span(output_descriptors),
				make_span(input_descriptors),
				queue
			),
			std::invalid_argument
		);
	}
}

TEST_CASE(
	"program_service::build places only the outputs it deduces and hands "
	"the builders the operands as placed",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const auto supplied = make_operand({ 3 }, numerical_type::int64);
	const std::array<const operand_descriptor*, 2> supplied_outputs = {
		nullptr, &supplied
	};
	const std::array<operand_descriptor, 4> input_descriptors = {
		make_operand({ 2, 3 }, numerical_type::float32),
		make_operand({ 1, 3 }, numerical_type::float32),
		make_operand({}, numerical_type::complex_float32),
		make_operand({ 0 }, numerical_type::uint8),
	};
	const auto placed = make_operand({ 2, 3 }, numerical_type::float64);
	const std::array<operand_descriptor, 2> expected_outputs = {
		placed, supplied
	};
	std::array<operand_descriptor, 2> output_descriptors;
	mock_command_queue queue;

	accepting_signature accepting(op);
	const operand_specification deduced({ 2, 3 }, numerical_type::float64);
	REQUIRE_CALL(
		accepting.signature,
		deduce(
			ANY(const operation_descriptor&),
			ANY(span<operand_specification>),
			ANY(span<const operand_specification>)
		)
	)
		.LR_SIDE_EFFECT(_2[0] = deduced)
		.SIDE_EFFECT(
			_2[1] = operand_specification({ 2, 3 }, numerical_type::float32)
		);

	// Asked for the deduced output only.
	mock_output_placement placement;
	REQUIRE_CALL(
		placement,
		place(std::size_t(0), ANY(const operand_specification&))
	)
		.LR_WITH(_2 == deduced)
		.LR_RETURN(placed);

	const auto same_operands = [&expected_outputs, &input_descriptors](
		span<const operand_descriptor> outputs,
		span<const operand_descriptor> inputs
	)
	{
		return
			std::equal(
				outputs.begin(), outputs.end(),
				expected_outputs.begin(), expected_outputs.end()
			) &&
			std::equal(
				inputs.begin(), inputs.end(),
				input_descriptors.begin(), input_descriptors.end()
			);
	};

	auto builder = std::make_unique<mock_program_builder>();
	const auto prog = std::make_shared<mock_program>();
	REQUIRE_CALL(*builder, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.LR_WITH(same_operands(_2, _3))
		.RETURN(backend_priority::normal);
	REQUIRE_CALL(
		*builder,
		build(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&),
			ANY(program_cache*)
		)
	)
		.LR_WITH(&_1 == &op)
		.LR_WITH(same_operands(_2, _3))
		.RETURN(prog);
	REQUIRE( programs.register_builder(std::move(builder)) );

	CHECK(
		programs.build(
			op,
			make_span(supplied_outputs),
			make_span(input_descriptors),
			placement,
			make_span(output_descriptors),
			queue
		) == prog
	);
	CHECK( output_descriptors == expected_outputs );
}

TEST_CASE(
	"program_service::build places no output when the signature rejects the "
	"operands",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const std::array<const operand_descriptor*, 2> supplied_outputs = {
		nullptr, nullptr
	};
	const std::array<operand_descriptor, 4> input_descriptors;
	std::array<operand_descriptor, 2> output_descriptors;
	mock_command_queue queue;

	accepting_signature accepting(op);
	REQUIRE_CALL(
		accepting.signature,
		deduce(
			ANY(const operation_descriptor&),
			ANY(span<operand_specification>),
			ANY(span<const operand_specification>)
		)
	)
		.THROW(std::invalid_argument("rejected"));

	// No expectation on place: calling it fails the test.
	const mock_output_placement placement;

	CHECK_THROWS_AS(
		programs.build(
			op,
			make_span(supplied_outputs),
			make_span(input_descriptors),
			placement,
			make_span(output_descriptors),
			queue
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"program_service::is_supported is true when a builder is suitable, "
	"without building",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const std::array<operand_descriptor, 2> output_descriptors;
	const std::array<operand_descriptor, 4> input_descriptors;
	mock_command_queue queue;

	// No expectation on build: calling it fails the test.
	auto builder = std::make_unique<mock_program_builder>();
	REQUIRE_CALL(*builder, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.RETURN(backend_priority::fallback);

	REQUIRE( programs.register_builder(std::move(builder)) );

	CHECK(
		programs.is_supported(
			op,
			make_span(output_descriptors),
			make_span(input_descriptors),
			queue
		)
	);
}

TEST_CASE(
	"program_service::is_supported is true when one of several builders "
	"is suitable",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const std::array<operand_descriptor, 2> output_descriptors;
	const std::array<operand_descriptor, 4> input_descriptors;
	mock_command_queue queue;

	auto builder1 = std::make_unique<mock_program_builder>();
	auto builder2 = std::make_unique<mock_program_builder>();

	REQUIRE_CALL(*builder1, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder1,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.RETURN(backend_priority::unsupported);

	REQUIRE_CALL(*builder2, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder2,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.RETURN(backend_priority::normal);

	REQUIRE( programs.register_builder(std::move(builder1)) );
	REQUIRE( programs.register_builder(std::move(builder2)) );

	CHECK(
		programs.is_supported(
			op,
			make_span(output_descriptors),
			make_span(input_descriptors),
			queue
		)
	);
}

TEST_CASE(
	"program_service::is_supported is false without builders",
	"[program_service]"
)
{
	const program_service programs;

	const mock_operation_a op;
	const std::array<operand_descriptor, 2> output_descriptors;
	const std::array<operand_descriptor, 4> input_descriptors;
	mock_command_queue queue;

	CHECK_FALSE(
		programs.is_supported(
			op,
			make_span(output_descriptors),
			make_span(input_descriptors),
			queue
		)
	);
}

TEST_CASE(
	"program_service::is_supported is false when no builder handles the "
	"operation",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_b op;
	const std::array<operand_descriptor, 2> output_descriptors;
	const std::array<operand_descriptor, 4> input_descriptors;
	mock_command_queue queue;

	// Registered for a different op id: must not be consulted.
	auto builder = std::make_unique<mock_program_builder>();
	REQUIRE_CALL(*builder, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());

	REQUIRE( programs.register_builder(std::move(builder)) );

	CHECK_FALSE(
		programs.is_supported(
			op,
			make_span(output_descriptors),
			make_span(input_descriptors),
			queue
		)
	);
}

TEST_CASE(
	"program_service::is_supported is false when every candidate reports "
	"unsupported",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const std::array<operand_descriptor, 2> output_descriptors;
	const std::array<operand_descriptor, 4> input_descriptors;
	mock_command_queue queue;

	auto builder1 = std::make_unique<mock_program_builder>();
	auto builder2 = std::make_unique<mock_program_builder>();

	REQUIRE_CALL(*builder1, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder1,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.RETURN(backend_priority::unsupported);

	REQUIRE_CALL(*builder2, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	REQUIRE_CALL(
		*builder2,
		get_suitability(
			ANY(const operation&),
			ANY(span<const operand_descriptor>),
			ANY(span<const operand_descriptor>),
			ANY(command_queue&)
		)
	)
		.RETURN(backend_priority::unsupported);

	REQUIRE( programs.register_builder(std::move(builder1)) );
	REQUIRE( programs.register_builder(std::move(builder2)) );

	CHECK_FALSE(
		programs.is_supported(
			op,
			make_span(output_descriptors),
			make_span(input_descriptors),
			queue
		)
	);
}
