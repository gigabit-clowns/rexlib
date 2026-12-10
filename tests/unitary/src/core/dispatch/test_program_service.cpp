// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/dispatch/program_service.hpp>

#include <rexlib/core/dispatch/admitted_operands.hpp>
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

// Admit the operands through a signature of @p op that takes two outputs
// and four inputs, and accepts whatever it is given.
admitted_operands admit(
	const mock_operation &op,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
)
{
	const mock_operation_signature signature;
	ALLOW_CALL(op, get_descriptor())
		.LR_RETURN(mock_descriptor());
	ALLOW_CALL(op, get_signature())
		.LR_RETURN(signature);
	ALLOW_CALL(signature, get_arity())
		.RETURN(operation_arity(2, 4));
	ALLOW_CALL(
		signature,
		accept(
			ANY(const operation_descriptor&),
			ANY(span<const operand_specification>),
			ANY(span<const operand_specification>)
		)
	);
	return admitted_operands::admit(op, output_descriptors, input_descriptors);
}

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
	const auto operands = admit(
		op,
		make_span(output_descriptors),
		make_span(input_descriptors)
	);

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
			operands,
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
	const auto operands = admit(
		op,
		make_span(output_descriptors),
		make_span(input_descriptors)
	);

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
			operands,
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
	const auto operands = admit(
		op,
		make_span(output_descriptors),
		make_span(input_descriptors)
	);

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
			operands,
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
	const auto operands = admit(
		op,
		make_span(output_descriptors),
		make_span(input_descriptors)
	);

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
			operands,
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
	const auto operands = admit(
		op,
		make_span(output_descriptors),
		make_span(input_descriptors)
	);

	auto builder = std::make_unique<mock_program_builder>();
	REQUIRE_CALL(*builder, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());

	REQUIRE( programs.register_builder(std::move(builder)) );

	CHECK_THROWS_AS(
		programs.build(
			op,
			operands,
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
	const auto operands = admit(
		op,
		make_span(output_descriptors),
		make_span(input_descriptors)
	);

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
			operands,
			queue
		),
		unsupported_operation_error
	);
}

TEST_CASE(
	"program_service::build hands the builders the admitted operands",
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
	const auto operands = admit(
		op,
		make_span(output_descriptors),
		make_span(input_descriptors)
	);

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

	CHECK( programs.build(op, operands, queue) == prog );
}

TEST_CASE(
	"program_service::build refuses operands admitted by another operation",
	"[program_service]"
)
{
	using Catch::Matchers::ContainsSubstring;

	program_service programs;

	const mock_operation_a admitting;
	const mock_operation_a op;
	const std::array<operand_descriptor, 2> output_descriptors;
	const std::array<operand_descriptor, 4> input_descriptors;
	mock_command_queue queue;
	const auto operands = admit(
		admitting,
		make_span(output_descriptors),
		make_span(input_descriptors)
	);

	ALLOW_CALL(op, get_descriptor())
		.LR_RETURN(mock_descriptor());

	// No expectation on get_suitability or build: calling either fails the
	// test.
	auto builder = std::make_unique<mock_program_builder>();
	REQUIRE_CALL(*builder, get_operation_id())
		.RETURN(operation_id::of<mock_operation_a>());

	REQUIRE( programs.register_builder(std::move(builder)) );

	CHECK_THROWS_WITH(
		programs.build(op, operands, queue),
		ContainsSubstring("rexlib.test.mock: ") &&
			ContainsSubstring("another operation")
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
