// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/dispatch/program_service.hpp>

#include <rexlib/core/exceptions/unsupported_operation_error.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/operation/operand_specification.hpp>

#include "../operation/mock/accepting_mock_operation.hpp"
#include "../operation/mock/mock_operation_signature.hpp"
#include "mock/mock_program_builder.hpp"
#include "../hardware/mock/mock_program.hpp"
#include "../hardware/mock/mock_command_queue.hpp"

#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

struct mock_operation_a
	: accepting_mock_operation
{
	~mock_operation_a() override = default;
};

struct mock_operation_b
	: accepting_mock_operation
{
	~mock_operation_b() override = default;
};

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
	"program_service::build checks the operands against the signature of "
	"the operation",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const mock_operation_signature signature;
	const std::vector<std::size_t> output_shape = { 2, 3 };
	const std::vector<std::size_t> input_shape = { 3 };
	const std::array<operand_descriptor, 1> output_descriptors = {
		operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(output_shape)),
			numerical_type::float64,
			nullptr
		)
	};
	const std::array<operand_descriptor, 1> input_descriptors = {
		operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(input_shape)),
			numerical_type::float32,
			nullptr
		)
	};
	mock_command_queue queue;

	const operand_specification output(output_shape, numerical_type::float64);
	const operand_specification input(input_shape, numerical_type::float32);
	trompeloeil::sequence order;
	REQUIRE_CALL(op, get_signature())
		.LR_RETURN(signature);
	REQUIRE_CALL(
		signature,
		accept(
			ANY(const operation_descriptor&),
			ANY(span<const operand_specification>),
			ANY(span<const operand_specification>)
		)
	)
		.LR_WITH(_2.size() == 1 && _2[0] == output)
		.LR_WITH(_3.size() == 1 && _3[0] == input)
		.IN_SEQUENCE(order);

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
		.IN_SEQUENCE(order)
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
		.IN_SEQUENCE(order)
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
	"program_service::build asks no builder when the signature rejects the "
	"operands",
	"[program_service]"
)
{
	program_service programs;

	const mock_operation_a op;
	const mock_operation_signature signature;
	const std::array<operand_descriptor, 1> output_descriptors;
	const std::array<operand_descriptor, 1> input_descriptors;
	mock_command_queue queue;
	const auto with_builder = GENERATE( false, true );

	REQUIRE_CALL(op, get_signature())
		.LR_RETURN(signature);

	// No expectation on get_suitability or build: calling them fails the
	// test.
	auto builder = std::make_unique<mock_program_builder>();
	ALLOW_CALL(*builder, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());
	if (with_builder)
	{
		REQUIRE( programs.register_builder(std::move(builder)) );
	}

	const auto build = [&]
	{
		programs.build(
			op,
			make_span(output_descriptors),
			make_span(input_descriptors),
			queue
		);
	};

	SECTION( "as an invalid argument" )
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

		CHECK_THROWS_AS( build(), std::invalid_argument );
	}

	SECTION( "as an axis out of range" )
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

		CHECK_THROWS_AS( build(), std::out_of_range );
	}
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
