// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/hardware/command.hpp>
#include <rexlib/core/span.hpp>

#include "mock/mock_buffer.hpp"
#include "mock/mock_command_timeline.hpp"
#include "mock/mock_program.hpp"
#include "same_contents.hpp"

#include <core/ndarray/content_stamp_source.hpp>

#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace rexlib;

TEST_CASE(
	"command default constructor produces null program and empty bindings",
	"[command]"
)
{
	const command cmd;
	CHECK( cmd.get_program() == nullptr );
	CHECK( cmd.get_outputs().empty() );
	CHECK( cmd.get_inputs().empty() );
	CHECK( cmd.get_input_stamps().empty() );
	CHECK( cmd.get_scratch().empty() );
	CHECK( cmd.get_dependencies().empty() );
}

TEST_CASE(
	"command program constructor sets the program and leaves bindings empty",
	"[command]"
)
{
	const auto prog = std::make_shared<mock_program>();
	const command cmd(prog);

	CHECK( cmd.get_program() == prog );
	CHECK( cmd.get_outputs().empty() );
	CHECK( cmd.get_inputs().empty() );
	CHECK( cmd.get_scratch().empty() );
	CHECK( cmd.get_dependencies().empty() );
}

TEST_CASE(
	"command::bind_outputs holds the buffers and returns *this",
	"[command]"
)
{
	const auto buf = std::make_shared<mock_buffer>();

	command cmd;
	command &returned = cmd.bind_outputs({ buf });

	CHECK( &returned == &cmd );
	REQUIRE( cmd.get_outputs().size() == 1 );
	CHECK( cmd.get_outputs()[0] == buf );
}

TEST_CASE(
	"command::bind_inputs holds the buffers and returns *this",
	"[command]"
)
{
	const auto buf = std::make_shared<mock_buffer>();

	command cmd;
	command &returned = cmd.bind_inputs({ buf });

	CHECK( &returned == &cmd );
	REQUIRE( cmd.get_inputs().size() == 1 );
	CHECK( cmd.get_inputs()[0] == buf );
}

TEST_CASE(
	"command::bind_scratch holds the buffers and returns *this",
	"[command]"
)
{
	const auto buf = std::make_shared<mock_buffer>();

	command cmd;
	command &returned = cmd.bind_scratch({ buf });

	CHECK( &returned == &cmd );
	REQUIRE( cmd.get_scratch().size() == 1 );
	CHECK( cmd.get_scratch()[0] == buf );
}

TEST_CASE(
	"command::bind_dependencies holds the tokens and returns *this",
	"[command]"
)
{
	const auto timeline = std::make_shared<mock_command_timeline>();

	command cmd;
	command &returned = cmd.bind_dependencies({
		command_token(timeline, 1),
		command_token(timeline, 2)
	});

	CHECK( &returned == &cmd );
	REQUIRE( cmd.get_dependencies().size() == 2 );
	CHECK( cmd.get_dependencies()[0].get_timeline() == timeline );
	CHECK( cmd.get_dependencies()[0].get_id() == 1u );
	CHECK( cmd.get_dependencies()[1].get_timeline() == timeline );
	CHECK( cmd.get_dependencies()[1].get_id() == 2u );
}

TEST_CASE(
	"command bind methods can be chained",
	"[command]"
)
{
	const auto prog = std::make_shared<mock_program>();

	command cmd(prog);
	cmd.bind_outputs({ std::make_shared<mock_buffer>() })
		.bind_inputs({ std::make_shared<mock_buffer>() })
		.bind_scratch({ std::make_shared<mock_buffer>() })
		.bind_dependencies({ command_token() });

	CHECK( cmd.get_outputs().size() == 1 );
	CHECK( cmd.get_inputs().size() == 1 );
	CHECK( cmd.get_scratch().size() == 1 );
	CHECK( cmd.get_dependencies().size() == 1 );
}

TEST_CASE(
	"command keeps what is bound after the caller's vector is gone",
	"[command]"
)
{
	const auto buf = std::make_shared<mock_buffer>();

	command cmd;
	{
		const std::vector<std::shared_ptr<buffer>> buffers = { buf };
		cmd.bind_outputs(buffers);
	}

	REQUIRE( cmd.get_outputs().size() == 1 );
	CHECK( cmd.get_outputs()[0] == buf );
}

TEST_CASE(
	"command takes over a vector that is moved into it",
	"[command]"
)
{
	std::vector<std::shared_ptr<buffer>> buffers = {
		std::make_shared<mock_buffer>(),
		std::make_shared<mock_buffer>()
	};
	const auto *data = buffers.data();

	command cmd;
	cmd.bind_outputs(std::move(buffers));

	CHECK( cmd.get_outputs().data() == data );
	CHECK( cmd.get_outputs().size() == 2 );
}

TEST_CASE(
	"command binding again replaces what was bound",
	"[command]"
)
{
	const auto first = std::make_shared<mock_buffer>();
	const auto second = std::make_shared<mock_buffer>();

	command cmd;
	cmd.bind_outputs({ first, first });
	cmd.bind_outputs({ second });

	REQUIRE( cmd.get_outputs().size() == 1 );
	CHECK( cmd.get_outputs()[0] == second );
}

TEST_CASE(
	"command copy constructor copies the program and what is bound",
	"[command]"
)
{
	const auto prog = std::make_shared<mock_program>();
	const auto buf = std::make_shared<mock_buffer>();

	command original(prog);
	original.bind_outputs({ buf });

	const command copy(original);

	CHECK( copy.get_program() == prog );
	REQUIRE( copy.get_outputs().size() == 1 );
	CHECK( copy.get_outputs()[0] == buf );
	CHECK( copy.get_outputs().data() != original.get_outputs().data() );
}

TEST_CASE(
	"command move constructor transfers the program and what is bound",
	"[command]"
)
{
	const auto prog = std::make_shared<mock_program>();
	const auto buf = std::make_shared<mock_buffer>();

	command original(prog);
	original.bind_outputs({ buf });

	const command moved(std::move(original));

	CHECK( moved.get_program() == prog );
	REQUIRE( moved.get_outputs().size() == 1 );
	CHECK( moved.get_outputs()[0] == buf );
}

TEST_CASE(
	"command copy assignment copies the program and what is bound",
	"[command]"
)
{
	const auto prog = std::make_shared<mock_program>();
	const auto buf = std::make_shared<mock_buffer>();

	command original(prog);
	original.bind_outputs({ buf });

	command copy;
	copy = original;

	CHECK( copy.get_program() == prog );
	REQUIRE( copy.get_outputs().size() == 1 );
	CHECK( copy.get_outputs()[0] == buf );
	CHECK( copy.get_outputs().data() != original.get_outputs().data() );
}

TEST_CASE(
	"command move assignment transfers the program and what is bound",
	"[command]"
)
{
	const auto prog = std::make_shared<mock_program>();
	const auto buf = std::make_shared<mock_buffer>();

	command original(prog);
	original.bind_outputs({ buf });

	command moved;
	moved = std::move(original);

	CHECK( moved.get_program() == prog );
	REQUIRE( moved.get_outputs().size() == 1 );
	CHECK( moved.get_outputs()[0] == buf );
}

TEST_CASE(
	"command::bind_inputs gives each input the stamp of no known contents",
	"[command][content_stamp]"
)
{
	const content_stamp_source source(true);
	const auto known = source.get();

	command cmd;
	cmd.bind_inputs({
		std::make_shared<mock_buffer>(),
		std::make_shared<mock_buffer>()
	});

	REQUIRE( cmd.get_input_stamps().size() == 2 );
	CHECK_FALSE( same_contents(cmd.get_input_stamps()[0], known) );
	CHECK_FALSE( same_contents(cmd.get_input_stamps()[1], known) );
}

TEST_CASE(
	"command::bind_input_stamps holds the stamps and returns *this",
	"[command][content_stamp]"
)
{
	const content_stamp_source first(true);
	const content_stamp_source second(true);
	const std::vector<content_stamp> stamps = { first.get(), second.get() };

	command cmd;
	cmd.bind_inputs({
		std::make_shared<mock_buffer>(),
		std::make_shared<mock_buffer>()
	});
	command &returned = cmd.bind_input_stamps(make_span(stamps));

	CHECK( &returned == &cmd );
	REQUIRE( cmd.get_input_stamps().size() == 2 );
	CHECK( same_contents(cmd.get_input_stamps()[0], first.get()) );
	CHECK( same_contents(cmd.get_input_stamps()[1], second.get()) );
	CHECK_FALSE( same_contents(cmd.get_input_stamps()[0], second.get()) );
}

TEST_CASE(
	"command::bind_input_stamps throws unless there is a stamp for each "
	"input",
	"[command][content_stamp]"
)
{
	const content_stamp_source source(true);
	const std::vector<content_stamp> one = { source.get() };
	const std::vector<content_stamp> three(3);

	command cmd;
	cmd.bind_inputs({
		std::make_shared<mock_buffer>(),
		std::make_shared<mock_buffer>()
	});

	CHECK_THROWS_AS(
		cmd.bind_input_stamps(make_span(one)),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		cmd.bind_input_stamps(make_span(three)),
		std::invalid_argument
	);
	CHECK( cmd.get_input_stamps().size() == 2 );
}

TEST_CASE(
	"command::bind_inputs drops the stamps of the inputs bound before",
	"[command][content_stamp]"
)
{
	const content_stamp_source source(true);
	const std::vector<content_stamp> stamps = { source.get() };

	command cmd;
	cmd.bind_inputs({ std::make_shared<mock_buffer>() })
		.bind_input_stamps(make_span(stamps));
	REQUIRE( same_contents(cmd.get_input_stamps()[0], source.get()) );

	// Another buffer does not hold what the stamp stands for.
	cmd.bind_inputs({ std::make_shared<mock_buffer>() });

	REQUIRE( cmd.get_input_stamps().size() == 1 );
	CHECK_FALSE( same_contents(cmd.get_input_stamps()[0], source.get()) );
}

TEST_CASE(
	"command copy constructor copies the stamps of the inputs",
	"[command][content_stamp]"
)
{
	const content_stamp_source source(true);
	const std::vector<content_stamp> stamps = { source.get() };

	command original;
	original.bind_inputs({ std::make_shared<mock_buffer>() })
		.bind_input_stamps(make_span(stamps));

	const command copy(original);

	REQUIRE( copy.get_input_stamps().size() == 1 );
	CHECK( same_contents(copy.get_input_stamps()[0], source.get()) );
	CHECK(
		copy.get_input_stamps().data() != original.get_input_stamps().data()
	);
}
