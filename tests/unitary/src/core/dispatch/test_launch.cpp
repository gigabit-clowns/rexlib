// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <core/dispatch/launch.hpp>

#include <rexlib/core/hardware/command.hpp>
#include <rexlib/core/hardware/command_token.hpp>
#include <rexlib/core/hardware/content_stamp.hpp>
#include <rexlib/core/hardware/program_scratch_requirement.hpp>
#include <rexlib/core/ndarray/access_hazard_tracker.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/system/access_flags.hpp>

#include <core/ndarray/content_stamp_source.hpp>

#include "fixtures/launch_fixture.hpp"
#include "../hardware/mock/mock_buffer.hpp"
#include "../hardware/mock/mock_command_queue.hpp"
#include "../hardware/mock/mock_command_timeline.hpp"
#include "../hardware/mock/mock_program.hpp"
#include "../hardware/same_contents.hpp"

#include <trompeloeil.hpp>

#include <array>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

class mock_launch_fixture
	: public test::launch_fixture
{
public:
	mock_launch_fixture()
		: test::launch_fixture(std::make_shared<mock_command_queue>())
		, program(std::make_shared<mock_program>())
		, queue(static_cast<mock_command_queue&>(*active_queue))
	{
	}

protected:
	// An array of four float32 over storage the library allocated.
	static array make_subject()
	{
		return make_allocated_array(
			std::make_shared<mock_buffer>(),
			make_descriptor({ 4 })
		);
	}

	static content_stamp_source& contents_of(const array &subject)
	{
		return *subject.get_implementation()->get_content_stamp_source();
	}

	// Let @ref program be launched any number of times without scratch,
	// by commands that complete at once. Every launch records the stamp its
	// command gives the first input.
	void allow_launches()
	{
		expectations.push_back(
			NAMED_ALLOW_CALL(*program, get_scratch_requirements())
				.RETURN(span<const program_scratch_requirement>())
		);
		expectations.push_back(
			NAMED_ALLOW_CALL(queue, submit(ANY(command)))
				.LR_SIDE_EFFECT(
					input_stamps.push_back(_1.get_input_stamps()[0])
				)
				.RETURN(command_token())
		);
	}

	// Launch @ref program on an input and an output.
	void launch_unary(const_array_ref input, const array &output)
	{
		launch(
			program,
			make_span(&output, 1),
			make_span(&input, 1),
			context
		);
	}

	std::shared_ptr<mock_program> program;
	mock_command_queue &queue;

	// The stamp of the first input of every command allowed by
	// allow_launches, oldest first.
	std::vector<content_stamp> input_stamps;

	std::vector<std::unique_ptr<trompeloeil::expectation>> expectations;
};

} // anonymous namespace

TEST_CASE_METHOD(
	mock_launch_fixture,
	"launch throws without a program",
	"[launch]"
)
{
	const auto output = make_subject();
	const auto source = make_subject();
	const const_array_ref input = source;

	CHECK_THROWS_AS(
		launch(nullptr, make_span(&output, 1), make_span(&input, 1), context),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	mock_launch_fixture,
	"launch throws when the device context has no active queue",
	"[launch]"
)
{
	const auto output = make_subject();
	const auto source = make_subject();
	const const_array_ref input = source;

	CHECK_THROWS_AS(
		launch(
			program,
			make_span(&output, 1),
			make_span(&input, 1),
			device_context()
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	mock_launch_fixture,
	"launch throws when an operand has no storage",
	"[launch]"
)
{
	const auto subject = make_subject();
	const const_array_ref subject_ref = subject;
	const array no_output;
	const const_array_ref no_input;

	CHECK_THROWS_AS(
		launch(
			program,
			make_span(&no_output, 1),
			make_span(&subject_ref, 1),
			context
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		launch(
			program,
			make_span(&subject, 1),
			make_span(&no_input, 1),
			context
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	mock_launch_fixture,
	"launch submits the program with the storage of the operands, after "
	"the commands that access them, and records the command on them",
	"[launch]"
)
{
	const auto timeline = std::make_shared<mock_command_timeline>();
	ALLOW_CALL(*timeline, is_complete(ANY(std::size_t)))
		.RETURN(false);

	const auto output = make_subject();
	const auto source = make_subject();
	const const_array_ref input = source;
	output.get_access_hazard_tracker()->add(
		command_token(timeline, 1),
		read_only
	);
	source.get_access_hazard_tracker()->add(
		command_token(timeline, 2),
		write_only
	);

	ALLOW_CALL(*program, get_scratch_requirements())
		.RETURN(span<const program_scratch_requirement>());
	REQUIRE_CALL(queue, submit(ANY(command)))
		.LR_WITH(_1.get_program() == program)
		.LR_WITH(_1.get_outputs().size() == 1)
		.LR_WITH(_1.get_outputs()[0].get() == output.get_storage())
		.LR_WITH(_1.get_inputs().size() == 1)
		.LR_WITH(_1.get_inputs()[0].get() == source.get_storage())
		.LR_WITH(_1.get_input_stamps().size() == 1)
		.LR_WITH(_1.get_scratch().empty())
		.LR_WITH(_1.get_dependencies().size() == 2)
		.RETURN(command_token(timeline, 3));

	launch(program, make_span(&output, 1), make_span(&input, 1), context);

	std::vector<command_token> writers;
	source.get_access_hazard_tracker()->collect(read_write, writers);
	REQUIRE( writers.size() == 2 );
	CHECK( writers[0].get_id() + writers[1].get_id() == 5u );

	std::vector<command_token> readers;
	output.get_access_hazard_tracker()->collect(read_only, readers);
	REQUIRE( readers.size() == 1 );
	CHECK( readers[0].get_id() == 3u );
}

TEST_CASE_METHOD(
	mock_launch_fixture,
	"launch tells a program that is launched many times whether an input "
	"holds what it held in an earlier launch",
	"[launch][content_stamp]"
)
{
	allow_launches();
	const auto subject = make_subject();
	const auto other = make_subject();
	const auto output = make_subject();

	SECTION( "the same while nothing writes it" )
	{
		launch_unary(subject, output);
		launch_unary(subject, output);
		launch_unary(subject.share_const(), output);

		REQUIRE( input_stamps.size() == 3 );
		CHECK( same_contents(input_stamps[1], input_stamps[0]) );
		CHECK( same_contents(input_stamps[2], input_stamps[0]) );
	}

	SECTION( "something else once a launch has written it" )
	{
		launch_unary(subject, output);
		launch_unary(other, subject);
		launch_unary(subject, output);
		launch_unary(subject, output);

		REQUIRE( input_stamps.size() == 4 );
		CHECK_FALSE( same_contents(input_stamps[2], input_stamps[0]) );
		CHECK( same_contents(input_stamps[3], input_stamps[2]) );
	}

	SECTION( "what it held before a launch that reads and writes it" )
	{
		launch_unary(subject, output);
		launch_unary(subject, subject);
		launch_unary(subject, output);

		REQUIRE( input_stamps.size() == 3 );
		CHECK( same_contents(input_stamps[1], input_stamps[0]) );
		CHECK_FALSE( same_contents(input_stamps[2], input_stamps[1]) );
	}

	SECTION( "each input its own" )
	{
		launch_unary(subject, output);
		launch_unary(other, output);
		launch_unary(subject, output);

		REQUIRE( input_stamps.size() == 3 );
		CHECK_FALSE( same_contents(input_stamps[1], input_stamps[0]) );
		CHECK( same_contents(input_stamps[2], input_stamps[0]) );
	}

	SECTION( "nothing known when its storage was supplied" )
	{
		const array supplied(
			std::make_shared<mock_buffer>(),
			make_descriptor({ 4 })
		);

		launch_unary(supplied, output);
		launch_unary(supplied, output);

		REQUIRE( input_stamps.size() == 2 );
		CHECK_FALSE( same_contents(input_stamps[1], input_stamps[0]) );
	}
}

TEST_CASE_METHOD(
	mock_launch_fixture,
	"launch takes the stamp of an input before it prepares the command",
	"[launch][content_stamp]"
)
{
	const auto subject = make_subject();
	const auto output = make_subject();
	const auto before = contents_of(subject).get();

	// A write to the input that comes while the command is prepared is not
	// among the commands it waits for, so its stamp is not the one to give.
	const std::array<program_scratch_requirement, 1> requirements = {{
		program_scratch_requirement(16, 8, memory_resource_affinity::device)
	}};
	ALLOW_CALL(*program, get_scratch_requirements())
		.LR_RETURN(
			span<const program_scratch_requirement>(
				requirements.data(),
				requirements.size()
			)
		);
	REQUIRE_CALL(
		*device_allocator,
		allocate(16u, 8u, ANY(command_queue*), ANY(command_token&))
	)
		.LR_SIDE_EFFECT(contents_of(subject).renew())
		.RETURN(std::make_shared<mock_buffer>());

	content_stamp given;
	REQUIRE_CALL(queue, submit(ANY(command)))
		.LR_SIDE_EFFECT(given = _1.get_input_stamps()[0])
		.RETURN(command_token());

	launch_unary(subject, output);

	CHECK( same_contents(given, before) );
	CHECK_FALSE( same_contents(given, contents_of(subject).get()) );
}

TEST_CASE_METHOD(
	mock_launch_fixture,
	"launch renews the contents of an output before it submits the command "
	"and once the command is recorded",
	"[launch][content_stamp]"
)
{
	const auto subject = make_subject();
	const auto source = make_subject();
	const auto before = contents_of(subject).get();

	// What a launch on another thread would read while the command is
	// submitted and not yet in the tracker.
	content_stamp during;
	ALLOW_CALL(*program, get_scratch_requirements())
		.RETURN(span<const program_scratch_requirement>());
	REQUIRE_CALL(queue, submit(ANY(command)))
		.LR_SIDE_EFFECT(during = contents_of(subject).get())
		.RETURN(command_token());

	launch_unary(source, subject);
	const auto after = contents_of(subject).get();

	CHECK( same_contents(during, during) );
	CHECK_FALSE( same_contents(during, before) );
	CHECK( same_contents(after, after) );
	CHECK_FALSE( same_contents(after, during) );
}

TEST_CASE_METHOD(
	mock_launch_fixture,
	"launch renews the contents of the outputs twice when the submission "
	"fails",
	"[launch][content_stamp]"
)
{
	const auto subject = make_subject();
	const auto source = make_subject();
	const auto before = contents_of(subject).get();

	content_stamp during;
	ALLOW_CALL(*program, get_scratch_requirements())
		.RETURN(span<const program_scratch_requirement>());
	REQUIRE_CALL(queue, submit(ANY(command)))
		.LR_SIDE_EFFECT(during = contents_of(subject).get())
		.THROW(std::runtime_error("The command failed midway."));

	CHECK_THROWS_AS( launch_unary(source, subject), std::runtime_error );
	const auto after = contents_of(subject).get();

	// The command may have written the output, and a launch on another
	// thread may have read it meanwhile, with the stamp it had then.
	CHECK_FALSE( same_contents(during, before) );
	CHECK( same_contents(after, after) );
	CHECK_FALSE( same_contents(after, during) );
}

TEST_CASE_METHOD(
	mock_launch_fixture,
	"launch keeps the contents of the outputs when it submits no command",
	"[launch][content_stamp]"
)
{
	const auto subject = make_subject();
	const auto source = make_subject();
	const auto before = contents_of(subject).get();

	REQUIRE_CALL(*program, get_scratch_requirements())
		.THROW(std::runtime_error("The program can not be launched."));

	CHECK_THROWS_AS( launch_unary(source, subject), std::runtime_error );

	CHECK( same_contents(contents_of(subject).get(), before) );
}
