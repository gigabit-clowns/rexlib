// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/ndarray/array_wait.hpp>

#include "../hardware/mock/mock_buffer.hpp"
#include "../hardware/mock/mock_command_timeline.hpp"
#include "../hardware/mock/mock_memory_resource.hpp"
#include "describe_contents.hpp"

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/access_hazard_tracker.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

// An array as the library allocates one, over memory the host cannot reach.
class device_array_fixture
{
public:
	device_array_fixture()
		: storage(std::make_shared<mock_buffer>())
		, subject(make_array(storage))
		, timeline(std::make_shared<mock_command_timeline>())
	{
		expectations.push_back(
			NAMED_ALLOW_CALL(resource, get_kind())
				.RETURN(memory_resource_kind::device_local)
		);
		expectations.push_back(
			NAMED_ALLOW_CALL(*storage, get_memory_resource())
				.LR_RETURN(std::ref(resource))
		);

		// Recording reads asks the timeline which of them are complete.
		expectations.push_back(
			NAMED_ALLOW_CALL(*timeline, is_complete(trompeloeil::_))
				.RETURN(false)
		);
	}

protected:
	mock_memory_resource resource;
	std::shared_ptr<mock_buffer> storage;
	array subject;
	std::shared_ptr<mock_command_timeline> timeline;
	std::vector<std::unique_ptr<trompeloeil::expectation>> expectations;

	static array make_array(std::shared_ptr<buffer> storage)
	{
		const std::vector<std::size_t> extents = {2, 2};

		return array(
			std::make_shared<const array_implementation>(
				array_implementation::make_allocated(
					std::move(storage),
					array_descriptor(
						strided_layout::make_contiguous_layout(
							make_span(extents)
						),
						numerical_type::float32
					)
				)
			)
		);
	}
};

} // anonymous namespace

TEST_CASE_METHOD(
	device_array_fixture,
	"wait waits for the command that writes the array and for every command "
	"that reads it",
	"[array_wait]"
)
{
	auto &tracker = *subject.get_access_hazard_tracker();
	tracker.add(command_token(timeline, 1), write_only);
	tracker.add(command_token(timeline, 2), read_only);
	tracker.add(command_token(timeline, 3), read_only);

	REQUIRE_CALL(*timeline, wait(1u));
	REQUIRE_CALL(*timeline, wait(2u));
	REQUIRE_CALL(*timeline, wait(3u));

	wait(const_array_ref(subject));
}

TEST_CASE_METHOD(
	device_array_fixture,
	"wait does not wait for the commands that wrote before the last write",
	"[array_wait]"
)
{
	auto &tracker = *subject.get_access_hazard_tracker();
	tracker.add(command_token(timeline, 1), write_only);
	tracker.add(command_token(timeline, 2), read_only);
	tracker.add(command_token(timeline, 3), write_only);

	REQUIRE_CALL(*timeline, wait(3u));

	wait(const_array_ref(subject));
}

TEST_CASE_METHOD(
	device_array_fixture,
	"wait returns at once for an array no command uses",
	"[array_wait]"
)
{
	// No wait is expected on the timeline: reaching it would fail the test.
	CHECK_NOTHROW( wait(const_array_ref(subject)) );
}

TEST_CASE_METHOD(
	device_array_fixture,
	"wait serves memory the host cannot reach, where get_host_data refuses",
	"[array_wait]"
)
{
	// The storage allows no get_host_ptr: asking for it would fail the test.
	subject.get_access_hazard_tracker()->add(
		command_token(timeline, 1),
		write_only
	);
	REQUIRE_CALL(*timeline, wait(1u));

	CHECK_NOTHROW( wait(const_array_ref(subject)) );
}

TEST_CASE_METHOD(
	device_array_fixture,
	"wait keeps the contents of an array known",
	"[array_wait]"
)
{
	const auto before = describe_contents(subject);

	wait(const_array_ref(subject));

	CHECK( describe_contents(subject).has_contents_of(before) );
}

TEST_CASE(
	"wait refuses an array with no storage",
	"[array_wait]"
)
{
	CHECK_THROWS_AS(
		wait(const_array_ref()),
		std::invalid_argument
	);
}
