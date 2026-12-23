// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/core/dispatch/dispatcher.hpp>

#include <rexlib/core/backend_priority.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/exceptions/unsupported_operation_error.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/access_hazard_tracker.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/const_array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operation_arity.hpp>
#include <rexlib/core/operation/operation_id.hpp>

#include <rexlib/core/hardware/command.hpp>
#include <rexlib/core/hardware/command_queue.hpp>
#include <rexlib/core/hardware/device.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/device_properties.hpp>
#include <rexlib/core/hardware/device_session.hpp>
#include <rexlib/core/hardware/memory_allocator.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/hardware/program_scratch_requirement.hpp>

#include "../operation/mock/mock_operation.hpp"
#include "../operation/mock/mock_operation_signature.hpp"
#include "mock/mock_program_builder.hpp"
#include "../hardware/mock/mock_device.hpp"
#include "../hardware/mock/mock_memory_resource.hpp"
#include "../hardware/mock/mock_memory_allocator.hpp"
#include "../hardware/mock/mock_command_queue.hpp"
#include "../hardware/mock/mock_command_timeline.hpp"
#include "../hardware/mock/mock_buffer.hpp"
#include "../hardware/mock/mock_program.hpp"
#include "../hardware/same_contents.hpp"
#include "../ndarray/describe_contents.hpp"

#include <trompeloeil.hpp>

#include <algorithm>
#include <array>
#include <memory>
#include <utility>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

using shape_type = operand_specification::shape_type;

array_descriptor make_descriptor(const shape_type &shape, numerical_type type)
{
	return array_descriptor(
		strided_layout::make_contiguous_layout(make_span(shape)),
		type
	);
}

std::vector<std::size_t> sorted_ids_of(span<const command_token> tokens)
{
	std::vector<std::size_t> result;
	for (const auto &token : tokens)
	{
		result.push_back(token.get_id());
	}
	std::sort(result.begin(), result.end());
	return result;
}

std::vector<std::size_t> sorted_ids_to_wait_for(
	const access_hazard_tracker &tracker,
	access_flags access
)
{
	std::vector<command_token> tokens;
	tracker.collect(access, tokens);
	return sorted_ids_of(make_span(tokens));
}

class eager_dispatcher_fixture
{
public:
	eager_dispatcher_fixture()
		: device(std::make_shared<mock_device>())
		, host_allocator(std::make_shared<mock_memory_allocator>())
		, device_allocator(std::make_shared<mock_memory_allocator>())
		, default_queue(std::make_shared<mock_command_queue>())
		, programs(std::make_shared<program_service>())
		, program(std::make_shared<mock_program>())
	{

		REQUIRE_CALL(
			*device,
			get_memory_resource(memory_resource_affinity::host)
		)
			.LR_RETURN(host_resource);
		REQUIRE_CALL(
			*device,
			get_memory_resource(memory_resource_affinity::device)
		)
			.LR_RETURN(device_resource);
		REQUIRE_CALL(host_resource, create_allocator())
			.RETURN(host_allocator);
		REQUIRE_CALL(device_resource, create_allocator())
			.RETURN(device_allocator);
		REQUIRE_CALL(*device, create_command_queue())
			.RETURN(default_queue);

		device_properties properties;
		properties.set_optimal_data_alignment(64);

		session = std::make_shared<device_session>(
			device,
			std::move(properties)
		);
		context = device_context(session);

		eager_dispatcher = make_eager_dispatcher(programs);

		// The output alignment query is harmless for tests that never allocate.
		expectations.push_back(
			NAMED_ALLOW_CALL(*device_allocator, get_max_alignment())
				.RETURN(std::size_t(256))
		);
		expectations.push_back(
			NAMED_ALLOW_CALL(*device_allocator, get_memory_resource())
				.LR_RETURN(device_resource)
		);
	}

protected:
	// The dispatcher hands the operation's description to the signature, so
	// that it can name the operand when it rejects a launch.
	static const operation_descriptor& mock_descriptor()
	{
		static REXLIB_CONST_CONSTEXPR auto outputs =
			make_operand_names("result");
		static REXLIB_CONST_CONSTEXPR auto inputs =
			make_operand_names("value");
		static const operation_descriptor instance =
			make_operation_descriptor("rexlib.test", "mock", outputs, inputs);
		return instance;
	}

	// Set up @ref op as an operation with the given operand counts, whose
	// signature is @ref signature.
	void expect_operation(operation_arity arity)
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
				.RETURN(arity)
		);
	}

	// Expect the signature to deduce every output as the given shape and data
	// type. This only happens when some output is not pre-allocated.
	void expect_deduction(shape_type out_shape, numerical_type out_type)
	{
		expectations.push_back(
			NAMED_REQUIRE_CALL(
				signature,
				deduce(
					ANY(const operation_descriptor&),
					ANY(span<operand_specification>),
					ANY(span<const operand_specification>)
				)
			)
				.SIDE_EFFECT(
					std::fill(
						_2.begin(),
						_2.end(),
						operand_specification(out_shape, out_type)
					)
				)
		);
	}

	// Expect the signature to be asked once about the operands, and to accept
	// them.
	void expect_acceptance()
	{
		expectations.push_back(
			NAMED_REQUIRE_CALL(
				signature,
				accept(
					ANY(const operation_descriptor&),
					ANY(span<const operand_specification>),
					ANY(span<const operand_specification>)
				)
			)
		);
	}

	// Expect the signature to be asked once about the operands, and to reject
	// them.
	void expect_rejection()
	{
		expectations.push_back(
			NAMED_REQUIRE_CALL(
				signature,
				accept(
					ANY(const operation_descriptor&),
					ANY(span<const operand_specification>),
					ANY(span<const operand_specification>)
				)
			)
				.THROW(std::invalid_argument("rejected"))
		);
	}

	// Register a builder so that the program service resolves @ref program for
	// @ref op.
	void register_program_builder()
	{
		auto builder = std::make_unique<mock_program_builder>();
		expectations.push_back(
			NAMED_REQUIRE_CALL(*builder, get_operation_id())
				.RETURN(operation_id::of<mock_operation>())
		);
		expectations.push_back(
			NAMED_REQUIRE_CALL(
				*builder,
				get_suitability(
					ANY(const operation&),
					ANY(span<const operand_descriptor>),
					ANY(span<const operand_descriptor>),
					ANY(command_queue&)
				)
			)
				.RETURN(backend_priority::normal)
		);
		expectations.push_back(
			NAMED_REQUIRE_CALL(
				*builder,
				build(
					ANY(const operation&),
					ANY(span<const operand_descriptor>),
					ANY(span<const operand_descriptor>),
					ANY(command_queue&),
					ANY(program_cache*)
				)
			)
				.LR_RETURN(program)
		);
		REQUIRE( programs->register_builder(std::move(builder)) );
	}

	// Make @ref program report the given scratch requirements
	// (none by default).
	void expect_program_scratch(
		span<const program_scratch_requirement> requirements = {}
	)
	{
		expectations.push_back(
			NAMED_REQUIRE_CALL(*program, get_scratch_requirements())
				.RETURN(requirements)
		);
	}

	// Create a tracked mock buffer that reports the device memory resource.
	std::shared_ptr<mock_buffer> make_buffer()
	{
		auto buffer = std::make_shared<mock_buffer>();
		expectations.push_back(
			NAMED_ALLOW_CALL(*buffer, get_memory_resource())
				.LR_RETURN(device_resource)
		);
		buffers.push_back(buffer);
		return buffer;
	}

	// Build a read-only input operand backed by freshly allocated storage.
	const_array make_input_with_storage(
		const shape_type &shape,
		numerical_type type
	)
	{
		array input_array(make_buffer(), make_descriptor(shape, type));
		return input_array.share_const();
	}

	// Expect a single command submission onto the active queue, carrying
	// @ref program and the given output, input and scratch buffers.
	void expect_command_submission(
		std::shared_ptr<buffer> output_buffer,
		std::shared_ptr<const buffer> input_storage,
		std::shared_ptr<buffer> scratch_buffer = nullptr
	)
	{
		auto &queue = static_cast<mock_command_queue&>(*default_queue);
		expectations.push_back(
			NAMED_REQUIRE_CALL(queue, submit(ANY(command)))
				.LR_WITH(_1.get_program() == program)
				.WITH(_1.get_outputs().size() == 1)
				.WITH(_1.get_outputs()[0] == output_buffer)
				.WITH(_1.get_inputs().size() == 1)
				.WITH(_1.get_inputs()[0] == input_storage)
				.WITH(
					scratch_buffer
						? (
							_1.get_scratch().size() == 1 &&
							_1.get_scratch()[0] == scratch_buffer
						)
						: _1.get_scratch().empty()
				)
				.RETURN(command_token())
		);
	}

	// Let @ref op be dispatched any number of times as a unary operation
	// that keeps the shape and the data type of its input. Every dispatch
	// records the descriptors the builder is given and the stamp the command
	// gives the input, allocates the output it is not given, and
	// submits a command that completes at once.
	void allow_unary_dispatches(shape_type shape, numerical_type type)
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
				.RETURN(operation_arity(1, 1))
		);
		expectations.push_back(
			NAMED_ALLOW_CALL(
				signature,
				deduce(
					ANY(const operation_descriptor&),
					ANY(span<operand_specification>),
					ANY(span<const operand_specification>)
				)
			)
				.SIDE_EFFECT(_2[0] = operand_specification(shape, type))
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

		auto builder = std::make_unique<mock_program_builder>();
		expectations.push_back(
			NAMED_ALLOW_CALL(*builder, get_operation_id())
				.RETURN(operation_id::of<mock_operation>())
		);
		expectations.push_back(
			NAMED_ALLOW_CALL(
				*builder,
				get_suitability(
					ANY(const operation&),
					ANY(span<const operand_descriptor>),
					ANY(span<const operand_descriptor>),
					ANY(command_queue&)
				)
			)
				.RETURN(backend_priority::normal)
		);
		expectations.push_back(
			NAMED_ALLOW_CALL(
				*builder,
				build(
					ANY(const operation&),
					ANY(span<const operand_descriptor>),
					ANY(span<const operand_descriptor>),
					ANY(command_queue&),
					ANY(program_cache*)
				)
			)
				.LR_SIDE_EFFECT(built_outputs.push_back(_2[0]))
				.LR_SIDE_EFFECT(built_inputs.push_back(_3[0]))
				.LR_RETURN(program)
		);
		REQUIRE( programs->register_builder(std::move(builder)) );

		expectations.push_back(
			NAMED_ALLOW_CALL(*program, get_scratch_requirements())
				.RETURN(span<const program_scratch_requirement>())
		);
		expectations.push_back(
			NAMED_ALLOW_CALL(
				*device_allocator,
				allocate(
					ANY(std::size_t),
					ANY(std::size_t),
					ANY(command_queue*),
					ANY(command_token&)
				)
			)
				.LR_RETURN(make_buffer())
		);

		auto &queue = static_cast<mock_command_queue&>(*default_queue);
		expectations.push_back(
			NAMED_ALLOW_CALL(queue, submit(ANY(command)))
				.LR_SIDE_EFFECT(
					input_stamps.push_back(_1.get_input_stamps()[0])
				)
				.RETURN(command_token())
		);
	}

	// Dispatch @ref op on an input, into an output if one is given.
	array dispatch_unary(const_array_ref input, array output = array())
	{
		eager_dispatcher->dispatch(
			op,
			make_span(&output, 1),
			make_span(&input, 1),
			context
		);
		return output;
	}

	std::shared_ptr<mock_device> device;
	std::shared_ptr<memory_allocator> host_allocator;
	std::shared_ptr<mock_memory_allocator> device_allocator;
	mock_memory_resource host_resource;
	mock_memory_resource device_resource;
	std::shared_ptr<command_queue> default_queue;
	std::shared_ptr<const device_session> session;
	device_context context;
	std::shared_ptr<program_service> programs;
	std::shared_ptr<dispatcher> eager_dispatcher;
	std::shared_ptr<mock_program> program;

	mock_operation op;
	mock_operation_signature signature;

	// What the builder was told of the operands, and the stamp the command
	// gave the input, in every dispatch allowed by allow_unary_dispatches, oldest
	// first.
	std::vector<operand_descriptor> built_outputs;
	std::vector<operand_descriptor> built_inputs;
	std::vector<content_stamp> input_stamps;

	// Keep mock buffers alive, and hold the named expectations so that they are
	// torn down (unlinked from their mocks) before the mocks they reference.
	std::vector<std::shared_ptr<mock_buffer>> buffers;
	std::vector<std::unique_ptr<trompeloeil::expectation>> expectations;
};

} // anonymous namespace


TEST_CASE(
	"eager_dispatcher dispatch throws when the device context has no "
	"active queue",
	"[eager_dispatcher]"
)
{
	const auto dispatcher = make_eager_dispatcher(
		std::make_shared<program_service>()
	);

	mock_operation op;
	array output;
	const const_array_ref input;

	// An empty device context exposes a null active queue.
	const device_context empty_context;

	CHECK_THROWS_AS(
		dispatcher->dispatch(
			op,
			make_span(&output, 1),
			make_span(&input, 0),
			empty_context
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch throws when the operand counts do not "
	"match the operation arity",
	"[eager_dispatcher]"
)
{
	ALLOW_CALL(op, get_signature())
		.LR_RETURN(signature);
	REQUIRE_CALL(signature, get_arity())
		.RETURN(operation_arity(1, 1));

	array output;
	const const_array_ref input;

	// One output but no inputs: violates the unary arity.
	CHECK_THROWS_AS(
		eager_dispatcher->dispatch(
			op,
			make_span(&output, 1),
			make_span(&input, 0),
			context
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch throws when an input operand lacks "
	"storage",
	"[eager_dispatcher]"
)
{
	expect_operation(operation_arity(1, 1));
	expect_deduction(shape_type{4}, numerical_type::float32);

	array output;           // Fresh output, storage to be resolved.
	const const_array_ref input; // Input without any backing storage.

	CHECK_THROWS_AS(
		eager_dispatcher->dispatch(
			op,
			make_span(&output, 1),
			make_span(&input, 1),
			context
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch accepts a pre-allocated output whose "
	"shape or data type differs from the deduced descriptor",
	"[eager_dispatcher]"
)
{
	// The operation deduces a contiguous {4} float32 output. A pre-allocated
	// output that differs in shape or data type is forwarded to the signature's
	// accept(), which decides its admissibility; here it admits it.
	shape_type user_shape;
	numerical_type user_type;
	std::tie(user_shape, user_type) = GENERATE(
		table<shape_type, numerical_type>({
			{ shape_type{2}, numerical_type::float32 }, // Different shape.
			{ shape_type{4}, numerical_type::float64 }, // Different data type.
		})
	);

	expect_operation(operation_arity(1, 1));

	// The signature is queried with the user-supplied output and accepts it.
	const operand_specification user_output(user_shape, user_type);
	expectations.push_back(
		NAMED_REQUIRE_CALL(
			signature,
			accept(
				ANY(const operation_descriptor&),
				ANY(span<const operand_specification>),
				ANY(span<const operand_specification>)
			)
		)
			.WITH(_2.size() == 1 && _2[0] == user_output)
	);

	register_program_builder();
	expect_program_scratch(); // No scratch required.

	// The pre-allocated output already owns storage, so no allocation happens:
	// the existing buffer is reused as-is and the command is submitted
	// normally.
	const auto output_buffer = make_buffer();
	array output(output_buffer, make_descriptor(user_shape, user_type));

	const const_array input_owner =
		make_input_with_storage(shape_type{4}, numerical_type::float32);
	const const_array_ref input = input_owner;
	expect_command_submission(output_buffer, input.share_storage());

	CHECK_NOTHROW(
		eager_dispatcher->dispatch(
			op,
			make_span(&output, 1),
			make_span(&input, 1),
			context
		)
	);

	// The pre-allocated storage is preserved.
	CHECK( output.get_storage() == output_buffer.get() );
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch rejects an undetermined output data type "
	"when nothing is pre-allocated to settle it",
	"[eager_dispatcher]"
)
{
	// A rule whose output type is free leaves it unknown for a user supplied
	// output to settle. With no output pre-allocated there is nothing to
	// settle it, and sizing a buffer from an unknown type would allocate
	// whatever get_size() happens to return, so this must be diagnosed
	// instead. No allocation and no program build may take place.
	expect_operation(operation_arity(1, 1));
	expect_deduction(shape_type{4}, numerical_type::unknown);

	array output; // No storage, so nothing determines the data type.

	const const_array input_owner =
		make_input_with_storage(shape_type{4}, numerical_type::float32);
	const const_array_ref input = input_owner;

	CHECK_THROWS_AS(
		eager_dispatcher->dispatch(
			op,
			make_span(&output, 1),
			make_span(&input, 1),
			context
		),
		std::invalid_argument
	);

	CHECK( output.get_storage() == nullptr );
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch builds the program, allocates output "
	"storage and submits the command to the active queue",
	"[eager_dispatcher]"
)
{
	shape_type out_shape;
	numerical_type out_type;
	std::tie(out_shape, out_type) = GENERATE(
		table<shape_type, numerical_type>({
			{ shape_type{4}, numerical_type::float32 },
			{ shape_type{2, 3}, numerical_type::float64 },
			{ shape_type{8}, numerical_type::int16 },
		})
	);

	expect_operation(operation_arity(1, 1));
	expect_deduction(out_shape, out_type);
	expect_acceptance();
	register_program_builder();
	expect_program_scratch(); // No scratch required.

	// Output storage is allocated from the device allocator, sized to fit the
	// deduced descriptor.
	const auto expected_size =
		compute_storage_requirement(make_descriptor(out_shape, out_type));
	const auto output_buffer = make_buffer();
	REQUIRE_CALL(
		*device_allocator,
		allocate(
			expected_size,
			ANY(std::size_t),
			ANY(command_queue*),
			ANY(command_token&)
		)
	)
		.RETURN(output_buffer);

	const const_array input_owner =
		make_input_with_storage(out_shape, out_type);
	const const_array_ref input = input_owner;
	expect_command_submission(output_buffer, input.share_storage());

	array output;
	eager_dispatcher->dispatch(
		op,
		make_span(&output, 1),
		make_span(&input, 1),
		context
	);

	// The freshly allocated storage is written back into the output operand.
	CHECK( output.get_storage() == output_buffer.get() );
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch reuses a matching pre-allocated output "
	"storage instead of allocating a new one",
	"[eager_dispatcher]"
)
{
	shape_type out_shape;
	numerical_type out_type;
	std::tie(out_shape, out_type) = GENERATE(
		table<shape_type, numerical_type>({
			{ shape_type{4}, numerical_type::float32 },
			{ shape_type{2, 3}, numerical_type::float64 },
			{ shape_type{8}, numerical_type::int16 },
		})
	);

	expect_operation(operation_arity(1, 1));
	expect_acceptance();
	register_program_builder();
	expect_program_scratch(); // No scratch required.

	// The output already owns storage with a matching descriptor. No allocate
	// expectation is set up: any call to the allocator would fail the test,
	// proving the existing storage is reused.
	const auto output_buffer = make_buffer();
	array output(output_buffer, make_descriptor(out_shape, out_type));

	const const_array input_owner =
		make_input_with_storage(out_shape, out_type);
	const const_array_ref input = input_owner;
	expect_command_submission(output_buffer, input.share_storage());

	eager_dispatcher->dispatch(
		op,
		make_span(&output, 1),
		make_span(&input, 1),
		context
	);

	// The pre-allocated storage is preserved.
	CHECK( output.get_storage() == output_buffer.get() );
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch allocates the scratch buffers required "
	"by the program and binds them to the submitted command",
	"[eager_dispatcher]"
)
{
	std::size_t scratch_size;
	std::size_t scratch_alignment;
	std::tie(scratch_size, scratch_alignment) = GENERATE(
		table<std::size_t, std::size_t>({
			{ 256, 16 },
			{ 1024, 64 },
			{ 64, 32 },
		})
	);

	expect_operation(operation_arity(1, 1));
	expect_deduction(shape_type{4}, numerical_type::float32);
	expect_acceptance();
	register_program_builder();

	const program_scratch_requirement scratch_requirement(
		scratch_size,
		scratch_alignment,
		memory_resource_affinity::device
	);
	expect_program_scratch(make_span(&scratch_requirement, 1));

	// The output (16 bytes) and the scratch buffers are both allocated from the
	// device allocator, distinguished here by their size.
	const auto output_size = compute_storage_requirement(
		make_descriptor(shape_type{4}, numerical_type::float32)
	);
	REQUIRE( output_size != scratch_size );

	const auto output_buffer = make_buffer();
	REQUIRE_CALL(
		*device_allocator,
		allocate(
			output_size,
			ANY(std::size_t),
			ANY(command_queue*),
			ANY(command_token&)
		)
	)
		.RETURN(output_buffer);

	const auto scratch_buffer = make_buffer();
	REQUIRE_CALL(
		*device_allocator,
		allocate(
			scratch_size,
			scratch_alignment,
			ANY(command_queue*),
			ANY(command_token&)
		)
	)
		.RETURN(scratch_buffer);

	const const_array input_owner =
		make_input_with_storage(shape_type{4}, numerical_type::float32);
	const const_array_ref input = input_owner;
	expect_command_submission(
		output_buffer,
		input.share_storage(),
		scratch_buffer
	);

	array output;
	eager_dispatcher->dispatch(
		op,
		make_span(&output, 1),
		make_span(&input, 1),
		context
	);
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch makes the command depend on the commands "
	"that still access its operands",
	"[eager_dispatcher]"
)
{
	const shape_type shape{4};
	const auto type = numerical_type::float32;

	expect_operation(operation_arity(1, 1));
	expect_acceptance();
	register_program_builder();
	expect_program_scratch(); // No scratch required.

	const auto timeline = std::make_shared<mock_command_timeline>();

	// A command still writes the output and another still reads it.
	array output(make_buffer(), make_descriptor(shape, type));
	auto &output_tracker = *output.get_access_hazard_tracker();
	output_tracker.add(command_token(timeline, 1), write_only);
	output_tracker.add(command_token(timeline, 2), read_only);

	// A command still writes the input and another still reads it.
	const const_array input_owner = make_input_with_storage(shape, type);
	const const_array_ref input = input_owner;
	auto &input_tracker = *input.get_access_hazard_tracker();
	input_tracker.add(command_token(timeline, 3), write_only);
	input_tracker.add(command_token(timeline, 4), read_only);

	// Reading the input does not conflict with the command that reads it.
	const std::vector<std::size_t> expected = { 1, 2, 3 };
	auto &queue = static_cast<mock_command_queue&>(*default_queue);
	REQUIRE_CALL(queue, submit(ANY(command)))
		.LR_WITH(sorted_ids_of(_1.get_dependencies()) == expected)
		.RETURN(command_token());

	eager_dispatcher->dispatch(
		op,
		make_span(&output, 1),
		make_span(&input, 1),
		context
	);
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch records the submitted command on its "
	"operands",
	"[eager_dispatcher]"
)
{
	const shape_type shape{4};
	const auto type = numerical_type::float32;

	expect_operation(operation_arity(1, 1));
	expect_acceptance();
	register_program_builder();
	expect_program_scratch(); // No scratch required.

	const auto timeline = std::make_shared<mock_command_timeline>();

	array output(make_buffer(), make_descriptor(shape, type));
	auto &output_tracker = *output.get_access_hazard_tracker();
	output_tracker.add(command_token(timeline, 1), write_only);
	output_tracker.add(command_token(timeline, 2), read_only);

	const const_array input_owner = make_input_with_storage(shape, type);
	const const_array_ref input = input_owner;
	auto &input_tracker = *input.get_access_hazard_tracker();
	input_tracker.add(command_token(timeline, 3), write_only);

	auto &queue = static_cast<mock_command_queue&>(*default_queue);
	REQUIRE_CALL(queue, submit(ANY(command)))
		.RETURN(command_token(timeline, 9));

	eager_dispatcher->dispatch(
		op,
		make_span(&output, 1),
		make_span(&input, 1),
		context
	);

	// The command is the write of the output, and replaces what was there.
	const std::vector<std::size_t> output_expected = { 9 };
	CHECK(
		sorted_ids_to_wait_for(output_tracker, write_only) == output_expected
	);

	// The command is one more read of the input.
	const std::vector<std::size_t> input_expected = { 3, 9 };
	CHECK(
		sorted_ids_to_wait_for(input_tracker, write_only) == input_expected
	);
	CHECK(
		sorted_ids_to_wait_for(input_tracker, read_only) ==
		std::vector<std::size_t>{ 3 }
	);
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch records the submitted command on an output "
	"it allocates",
	"[eager_dispatcher]"
)
{
	const shape_type shape{4};
	const auto type = numerical_type::float32;

	expect_operation(operation_arity(1, 1));
	expect_deduction(shape, type);
	expect_acceptance();
	register_program_builder();
	expect_program_scratch(); // No scratch required.

	const auto output_buffer = make_buffer();
	REQUIRE_CALL(
		*device_allocator,
		allocate(
			ANY(std::size_t),
			ANY(std::size_t),
			ANY(command_queue*),
			ANY(command_token&)
		)
	)
		.RETURN(output_buffer);

	const const_array input_owner = make_input_with_storage(shape, type);
	const const_array_ref input = input_owner;

	const auto timeline = std::make_shared<mock_command_timeline>();
	auto &queue = static_cast<mock_command_queue&>(*default_queue);
	REQUIRE_CALL(queue, submit(ANY(command)))
		.WITH(_1.get_dependencies().empty())
		.RETURN(command_token(timeline, 9));

	array output;
	eager_dispatcher->dispatch(
		op,
		make_span(&output, 1),
		make_span(&input, 1),
		context
	);

	REQUIRE( output.get_access_hazard_tracker() != nullptr );
	const std::vector<std::size_t> expected = { 9 };
	CHECK(
		sorted_ids_to_wait_for(
			*output.get_access_hazard_tracker(),
			read_only
		) == expected
	);
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch leaves its operands as they were when the "
	"queue rejects the command",
	"[eager_dispatcher]"
)
{
	const shape_type shape{4};
	const auto type = numerical_type::float32;

	expect_operation(operation_arity(1, 1));
	expect_acceptance();
	register_program_builder();
	expect_program_scratch(); // No scratch required.

	const auto timeline = std::make_shared<mock_command_timeline>();

	array output(make_buffer(), make_descriptor(shape, type));
	auto &output_tracker = *output.get_access_hazard_tracker();
	output_tracker.add(command_token(timeline, 1), write_only);

	const const_array input_owner = make_input_with_storage(shape, type);
	const const_array_ref input = input_owner;

	auto &queue = static_cast<mock_command_queue&>(*default_queue);
	REQUIRE_CALL(queue, submit(ANY(command)))
		.THROW(std::invalid_argument("rejected"));

	CHECK_THROWS_AS(
		eager_dispatcher->dispatch(
			op,
			make_span(&output, 1),
			make_span(&input, 1),
			context
		),
		std::invalid_argument
	);

	const std::vector<std::size_t> expected = { 1 };
	CHECK( sorted_ids_to_wait_for(output_tracker, read_only) == expected );
	CHECK(
		sorted_ids_to_wait_for(
			*input.get_access_hazard_tracker(),
			write_only
		).empty()
	);
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch makes the command wait for the commands "
	"that still use the memory it allocates",
	"[eager_dispatcher]"
)
{
	const shape_type shape{4};
	const auto type = numerical_type::float32;
	const std::size_t scratch_size = 256;
	const std::size_t scratch_alignment = 16;

	expect_operation(operation_arity(1, 1));
	expect_deduction(shape, type);
	expect_acceptance();
	register_program_builder();

	const program_scratch_requirement scratch_requirement(
		scratch_size,
		scratch_alignment,
		memory_resource_affinity::device
	);
	expect_program_scratch(make_span(&scratch_requirement, 1));

	const auto output_size =
		compute_storage_requirement(make_descriptor(shape, type));
	REQUIRE( output_size != scratch_size );

	// The allocator hands out memory that earlier commands still use, both
	// for the output and for the scratch buffer.
	const auto timeline = std::make_shared<mock_command_timeline>();

	const auto output_buffer = make_buffer();
	REQUIRE_CALL(
		*device_allocator,
		allocate(
			output_size,
			ANY(std::size_t),
			ANY(command_queue*),
			ANY(command_token&)
		)
	)
		.LR_SIDE_EFFECT(_4 = command_token(timeline, 1))
		.RETURN(output_buffer);

	const auto scratch_buffer = make_buffer();
	REQUIRE_CALL(
		*device_allocator,
		allocate(
			scratch_size,
			scratch_alignment,
			ANY(command_queue*),
			ANY(command_token&)
		)
	)
		.LR_SIDE_EFFECT(_4 = command_token(timeline, 2))
		.RETURN(scratch_buffer);

	const const_array input_owner = make_input_with_storage(shape, type);
	const const_array_ref input = input_owner;

	const std::vector<std::size_t> expected = { 1, 2 };
	auto &queue = static_cast<mock_command_queue&>(*default_queue);
	REQUIRE_CALL(queue, submit(ANY(command)))
		.LR_WITH(sorted_ids_of(_1.get_dependencies()) == expected)
		.RETURN(command_token(timeline, 9));

	array output;
	eager_dispatcher->dispatch(
		op,
		make_span(&output, 1),
		make_span(&input, 1),
		context
	);

	// The submitted command is now the write of the output.
	const std::vector<std::size_t> output_expected = { 9 };
	CHECK(
		sorted_ids_to_wait_for(
			*output.get_access_hazard_tracker(),
			read_only
		) == output_expected
	);
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch gives known contents to the output it "
	"allocates, and to no output over supplied storage",
	"[eager_dispatcher]"
)
{
	const shape_type shape{4};
	const auto type = numerical_type::float32;
	allow_unary_dispatches(shape, type);
	const auto seed = make_input_with_storage(shape, type);

	const auto allocated = dispatch_unary(seed);
	CHECK(
		describe_contents(allocated).has_contents_of(
			describe_contents(allocated)
		)
	);

	const auto supplied = dispatch_unary(
		seed,
		array(make_buffer(), make_descriptor(shape, type))
	);
	CHECK_FALSE(
		describe_contents(supplied).has_contents_of(
			describe_contents(supplied)
		)
	);
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch tells the command whether an input holds "
	"what it held in an earlier dispatch",
	"[eager_dispatcher]"
)
{
	const shape_type shape{4};
	const auto type = numerical_type::float32;
	allow_unary_dispatches(shape, type);
	const auto seed = make_input_with_storage(shape, type);
	auto subject = dispatch_unary(seed);
	input_stamps.clear();

	SECTION( "the same while nothing writes it" )
	{
		dispatch_unary(subject);
		dispatch_unary(subject);
		dispatch_unary(subject.share_const());

		REQUIRE( input_stamps.size() == 3 );
		CHECK( same_contents(input_stamps[1], input_stamps[0]) );
		CHECK( same_contents(input_stamps[2], input_stamps[0]) );
	}

	SECTION( "something else once a dispatch has written it" )
	{
		dispatch_unary(subject);
		dispatch_unary(seed, subject.share());
		dispatch_unary(subject);
		dispatch_unary(subject);

		REQUIRE( input_stamps.size() == 4 );
		CHECK_FALSE(
			same_contents(input_stamps[2], input_stamps[0])
		);
		CHECK( same_contents(input_stamps[3], input_stamps[2]) );
	}

	SECTION( "what it held before a dispatch that reads and writes it" )
	{
		dispatch_unary(subject);
		dispatch_unary(subject, subject.share());
		dispatch_unary(subject);

		REQUIRE( input_stamps.size() == 3 );
		CHECK( same_contents(input_stamps[1], input_stamps[0]) );
		CHECK_FALSE(
			same_contents(input_stamps[2], input_stamps[1])
		);
	}

	SECTION( "nothing known when its storage was supplied" )
	{
		dispatch_unary(seed);
		dispatch_unary(seed);

		REQUIRE( input_stamps.size() == 2 );
		CHECK_FALSE(
			same_contents(input_stamps[1], input_stamps[0])
		);
	}

	SECTION( "nothing known once its storage was handed out" )
	{
		dispatch_unary(subject);
		const auto handed_out = subject.share_storage();
		dispatch_unary(subject);

		REQUIRE( input_stamps.size() == 2 );
		CHECK_FALSE(
			same_contents(input_stamps[1], input_stamps[0])
		);
	}
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch builds from descriptors that say nothing of "
	"the contents of the inputs",
	"[eager_dispatcher]"
)
{
	const shape_type shape{4};
	const auto type = numerical_type::float32;
	allow_unary_dispatches(shape, type);
	const auto seed = make_input_with_storage(shape, type);
	const auto subject = dispatch_unary(seed);
	built_inputs.clear();
	input_stamps.clear();

	// The contents are known, and reach the command only: a program is
	// built for a layout and launched on contents.
	dispatch_unary(subject);
	dispatch_unary(subject);

	REQUIRE( built_inputs.size() == 2 );
	REQUIRE( input_stamps.size() == 2 );
	CHECK( same_contents(input_stamps[1], input_stamps[0]) );
	CHECK( built_inputs[1] == built_inputs[0] );
	CHECK_FALSE( built_inputs[1].has_contents_of(built_inputs[0]) );
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch renews the contents of an output before it "
	"submits the command and once the command is recorded",
	"[eager_dispatcher]"
)
{
	const shape_type shape{4};
	const auto type = numerical_type::float32;
	allow_unary_dispatches(shape, type);
	const auto seed = make_input_with_storage(shape, type);
	auto subject = dispatch_unary(seed);

	// What a dispatch on another thread would read while the command is
	// submitted and not yet in the tracker.
	const auto before = describe_contents(subject);
	operand_descriptor during;
	auto &queue = static_cast<mock_command_queue&>(*default_queue);
	REQUIRE_CALL(queue, submit(ANY(command)))
		.LR_SIDE_EFFECT(during = describe_contents(subject))
		.RETURN(command_token());

	dispatch_unary(seed, subject.share());
	const auto after = describe_contents(subject);

	CHECK( during.has_contents_of(during) );
	CHECK_FALSE( during.has_contents_of(before) );
	CHECK( after.has_contents_of(after) );
	CHECK_FALSE( after.has_contents_of(during) );
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch renews the contents of the outputs of a "
	"command that fails when it is submitted",
	"[eager_dispatcher]"
)
{
	const shape_type shape{4};
	const auto type = numerical_type::float32;
	allow_unary_dispatches(shape, type);
	const auto seed = make_input_with_storage(shape, type);
	auto subject = dispatch_unary(seed);

	const auto before = describe_contents(subject);
	auto &queue = static_cast<mock_command_queue&>(*default_queue);
	REQUIRE_CALL(queue, submit(ANY(command)))
		.THROW(std::runtime_error("The command failed midway."));

	CHECK_THROWS_AS(
		dispatch_unary(seed, subject.share()),
		std::runtime_error
	);

	const auto after = describe_contents(subject);
	CHECK( after.has_contents_of(after) );
	CHECK_FALSE( after.has_contents_of(before) );
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch keeps the contents of the outputs when it "
	"submits no command",
	"[eager_dispatcher]"
)
{
	const shape_type shape{4};
	const auto type = numerical_type::float32;
	allow_unary_dispatches(shape, type);
	const auto seed = make_input_with_storage(shape, type);
	auto subject = dispatch_unary(seed);

	const auto before = describe_contents(subject);
	REQUIRE_CALL(*program, get_scratch_requirements())
		.THROW(std::runtime_error("The program can not be launched."));

	CHECK_THROWS_AS(
		dispatch_unary(seed, subject.share()),
		std::runtime_error
	);

	CHECK( describe_contents(subject).has_contents_of(before) );
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch builds for a contiguous output in the memory "
	"of the device allocator when none is supplied",
	"[eager_dispatcher]"
)
{
	const shape_type shape{2, 3};
	const auto type = numerical_type::float32;
	allow_unary_dispatches(shape, type);
	const auto seed = make_input_with_storage(shape, type);

	dispatch_unary(seed);

	REQUIRE( built_outputs.size() == 1 );
	CHECK(
		built_outputs[0] ==
		operand_descriptor(make_descriptor(shape, type), &device_resource)
	);
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch leaves the outputs as they were when the "
	"signature rejects one",
	"[eager_dispatcher]"
)
{
	const shape_type shape{4};
	const auto type = numerical_type::float32;
	const auto input_owner = make_input_with_storage(shape, type);
	const const_array_ref input = input_owner;
	const auto supplied = make_buffer();
	expect_rejection();

	// Neither an allocation nor a builder is expected: either fails the test.
	SECTION( "when it is the only one" )
	{
		expect_operation(operation_arity(1, 1));
		array output(supplied, make_descriptor(shape, type));

		CHECK_THROWS_AS(
			eager_dispatcher->dispatch(
				op,
				make_span(&output, 1),
				make_span(&input, 1),
				context
			),
			std::invalid_argument
		);

		CHECK( output.get_storage() == supplied.get() );
	}

	SECTION( "when another is not supplied" )
	{
		expect_operation(operation_arity(2, 1));
		expect_deduction(shape, type);
		std::array<array, 2> outputs = {
			array(),
			array(supplied, make_descriptor(shape, type))
		};

		CHECK_THROWS_AS(
			eager_dispatcher->dispatch(
				op,
				make_span(outputs),
				make_span(&input, 1),
				context
			),
			std::invalid_argument
		);

		CHECK( outputs[0].get_storage() == nullptr );
		CHECK( outputs[1].get_storage() == supplied.get() );
	}
}

TEST_CASE_METHOD(
	eager_dispatcher_fixture,
	"eager_dispatcher dispatch allocates no output when the operation is "
	"not supported",
	"[eager_dispatcher]"
)
{
	const shape_type shape{4};
	const auto type = numerical_type::float32;
	expect_operation(operation_arity(1, 1));
	expect_deduction(shape, type);
	expect_acceptance();
	const auto input = make_input_with_storage(shape, type);

	array output;
	const const_array_ref input_ref = input;
	CHECK_THROWS_AS(
		eager_dispatcher->dispatch(
			op,
			make_span(&output, 1),
			make_span(&input_ref, 1),
			context
		),
		unsupported_operation_error
	);

	CHECK( output.get_storage() == nullptr );
}

TEST_CASE(
	"make_eager_dispatcher builds a non-null dispatcher",
	"[eager_dispatcher]"
)
{
	const auto command_manager = std::make_shared<program_service>();

	const auto dispatcher = make_eager_dispatcher(command_manager);

	CHECK( dispatcher != nullptr );
}

TEST_CASE(
	"make_eager_dispatcher throws when the program service is null",
	"[eager_dispatcher]"
)
{
	CHECK_THROWS_AS(
		make_eager_dispatcher(
			std::shared_ptr<const program_service>()
		),
		std::invalid_argument
	);
}
